#include <QMenuBar>

#include "window.h"
#include "canvas.h"
#include "loader.h"
#include "shaderlightprefs.h"
#include "backdropsettingsdialog.h"
#include "speedmousedialog.h"
#include "settingsdialog.h"
#include <QDrag>
#include <QToolBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QHBoxLayout>

// For OpenGL we need an actual version >= 3.3 as we use glsl 330
// For OpenGL ES we need an actual version >= 3.0 as we use glsl 300
const QMap<QSurfaceFormat::RenderableType,QPair<int,int>> minRenderVersion = {
    {QSurfaceFormat::OpenGLES,{3,0}},
    {QSurfaceFormat::OpenGL,{3,3}}
};

const QMap<QSurfaceFormat::RenderableType,QString> renderName = {
    {QSurfaceFormat::OpenGLES, QString("OpenGL ES")},
    {QSurfaceFormat::OpenGL, QString("OpenGL")}
};

QSurfaceFormat prepareFormat(QSurfaceFormat::RenderableType requested) {
    QSurfaceFormat fmt;
    fmt.setRenderableType(requested);
    fmt.setVersion(minRenderVersion[requested].first,minRenderVersion[requested].second);
    if (requested == QSurfaceFormat::OpenGL)
        fmt.setProfile(QSurfaceFormat::CoreProfile);
    return fmt;
}

bool testRender(QSurfaceFormat::RenderableType requested) {
    // Prepare a test format with requested renderer
    QSurfaceFormat testFmt = prepareFormat(requested);
    QOpenGLContext ctx;
    ctx.setFormat(testFmt);
    if (ctx.create()) {
        int vMaj = ctx.format().majorVersion();
        int vMin = ctx.format().minorVersion();
        QString infoReq = QString("Requested %1 version %2.%3 -->")
                              .arg(renderName[requested])
                              .arg(minRenderVersion[requested].first)
                              .arg(minRenderVersion[requested].second);
        QString infoGet = QString(" Obtained version %1.%2").arg(vMaj).arg(vMin);
        qDebug().noquote() << infoReq << infoGet;
        if ( (vMaj < minRenderVersion[requested].first) || ((vMaj >= minRenderVersion[requested].first) && (vMin < minRenderVersion[requested].second)) ) {
            qDebug().noquote() << QString("  An %1 context has been successfully created\n"
                    "  but it did not meet the minimal requirements %2.%3")
                    .arg(renderName[requested])
                    .arg(minRenderVersion[requested].first)
                    .arg(minRenderVersion[requested].second);
            return false;
        } else {
            return true;
        }
    } else {
        qWarning() << "Could not created an " << renderName[requested] << " context";
        return false;
    }
}

QSurfaceFormat::RenderableType resolveRenderable(QSurfaceFormat::RenderableType requested) {
    QSurfaceFormat::RenderableType theOtherOne = (requested == QSurfaceFormat::OpenGLES) ?
                                                     QSurfaceFormat::OpenGL :
                                                     QSurfaceFormat::OpenGLES;
    if (testRender(requested)) {
        return requested;
    } else if (testRender(theOtherOne)) {
        return theOtherOne;
    } else {
        QMessageBox::critical(nullptr,"fstl-e Critical","No OpenGL context (desktop or ES) could be created.\n"
                                                        "OpenGL 3.3 or OpenGL ES 3.0 is required.\n"
                                                        "Run on the command line to see actual context obatined.");
        qFatal("No OpenGL context (desktop or ES) could be created.");
    }
}


// This part for OpenGL ES Only
// const int minRenderMajor = 3;
// const int minRenderMinor = 0;

// void testRender() {
//     QSurfaceFormat testFmt;
//     testFmt.setRenderableType(QSurfaceFormat::OpenGLES);
//     testFmt.setVersion(minRenderMajor,minRenderMinor);
//     QOpenGLContext ctx;
//     ctx.setFormat(testFmt);
//     if (ctx.create()) {
//         int vMaj = ctx.format().majorVersion();
//         int vMin = ctx.format().minorVersion();
//         qDebug() << QString("Requested OpenGL ES : %1.%2").arg(minRenderMajor).arg(minRenderMinor);
//         qDebug() << QString("Obtained OpenGL ES : %1.%2").arg(vMaj).arg(vMin);
//         if ( (vMaj < minRenderMajor) || ((vMaj >= minRenderMajor) && (vMin < minRenderMinor)) ) {
//             qFatal("An OpenGL ES context has been created but did not meet the minimal requirements");
//         }
//     } else {
//         qFatal("An OpenGL ES context could not been created.");
//     }
// }

const QString Window::RECENT_FILE_KEY = "recentFiles";
const QString Window::INVERT_ZOOM_KEY = "invertZoom";
const QString Window::AUTORELOAD_KEY = "autoreload";
const QString Window::DRAW_AXES_KEY = "drawAxes";
const QString Window::PROJECTION_KEY = "projection";
const QString Window::DRAW_MODE_KEY = "drawMode";
const QString Window::WINDOW_GEOM_KEY = "windowGeometry";
const QString Window::RESET_TRANSFORM_ON_LOAD_KEY = "resetTransformOnLoad";
const QString Window::HIDE_MENU_BAR = "hideMenuBar";
const QString Window::DRAW_INFOS_KEY = "drawInfos";
const QString Window::DRAW_LOGO_KEY = "drawLogo";
const QString Window::DRAW_WATERMARK_KEY = "drawWatermark";


const QKeySequence Window::shortcutOpen = Qt::Key_O;
const QKeySequence Window::shortcutReload = Qt::Key_R;
const QKeySequence Window::shortcutScreenshot = Qt::Key_S;
const QKeySequence Window::shortcutQuit = Qt::Key_Q;
const QKeySequence Window::shortcutDrawModeSettings = Qt::Key_P;
const QKeySequence Window::shortcutBackdropSettings = Qt::Key_B;
const QKeySequence Window::shortcutDrawAxes = Qt::Key_A;
const QKeySequence Window::shortcutMeasure = Qt::Key_D;
const QKeySequence Window::shortcutSection = Qt::Key_E;
const QKeySequence Window::shortcutPlane[3] = {Qt::Key_X, Qt::Key_Y, Qt::Key_Z};
const QKeySequence Window::shortcutFlip = Qt::Key_V;
const QKeySequence Window::shortcutGhost = Qt::Key_G;
const QKeySequence Window::shortcutHideMenuBar = Qt::Key_M;
const QKeySequence Window::shortcutFullscreen = Qt::Key_F;
const QKeySequence Window::shortcutHelp = Qt::Key_H;
const QKeySequence Window::shortcutDrawInfos = Qt::Key_I;
const QKeySequence Window::shortcutDrawLogo = Qt::Key_L;
const QKeySequence Window::shortcutDrawWatermark = Qt::Key_K;

const QKeySequence Window::shortcutCenterView = Qt::Key_C;
const QKeySequence Window::shortcutDefaultView = Qt::Key_0;
const QKeySequence Window::shortcutTopView = Qt::Key_1;
const QKeySequence Window::shortcutBottomView = Qt::Key_2;
const QKeySequence Window::shortcutFrontView = Qt::Key_3;
const QKeySequence Window::shortcutRearView = Qt::Key_4;
const QKeySequence Window::shortcutLeftView = Qt::Key_5;
const QKeySequence Window::shortcutRightView = Qt::Key_6;

Window::Window(QWidget *parent) :
    QMainWindow(parent),
    open_action(new QAction("Open", this)),
    about_action(new QAction("About", this)),
    help_action(new QAction("Help",this)),
    quit_action(new QAction("Quit", this)),
    perspective_action(new QAction("Perspective", this)),
    orthographic_action(new QAction("Orthographic", this)),
    shaded_action(new QAction("Shaded", this)),
    wireframe_action(new QAction("Wireframe", this)),
    surfaceangle_action(new QAction("Surface Angle", this)),
    meshlight_action(new QAction("Shaded ambient and directive light source", this)),
    prefs_action(new QAction("Preferences")),
    //backdropSettings_action(new QAction("Background Settings")),
    axes_action(new QAction("Draw Axes and Rulers", this)),
    measure_action(new QAction("Measure Distance", this)),
    section_action(new QAction("Section View", this)),
    infos_action(new QAction("Draw Infos", this)),
    logo_action(new QAction("Draw Logo (config in prefs)", this)),
    watermark_action(new QAction("Draw Watermark (config in prefs)", this)),
    invert_zoom_action(new QAction("Invert Zoom", this)),
    reload_action(new QAction("Reload", this)),
    autoreload_action(new QAction("Autoreload", this)),
    save_screenshot_action(new QAction("Save Screenshot", this)),
    hide_menuBar_action(new QAction("Hide Menu Bar", this)),
    fullscreen_action(new QAction("Toggle Fullscreen",this)),
    resetTransformOnLoadAction(new QAction("Reset rotation on load",this)),
    setGLSizeAction(new QAction("Set Viewport Size",this)),
    recent_files_group(new QActionGroup(this)),
    recent_files_clear_action(new QAction("Clear recent files", this)),
    watcher(new QFileSystemWatcher(this))

{
    // This is to correct wayland error message
    // submenu has to be a child of menu
    QMenu* file_menu = menuBar()->addMenu("File");
    recent_files = new QMenu("Open recent", file_menu);

    QString currentPlatform = QGuiApplication::platformName();
    qDebug() << "Current platform : " << currentPlatform;

    // showFullScreen seems to work well beginning with Qt 6.3.0
    if (currentPlatform == "wayland") {
        if (QLibraryInfo::version() < QVersionNumber(6, 3, 0)) {
            waylandQtStatus = WAYLAND_OLD_QT;
        } else {
            waylandQtStatus = WAYLAND_RECENT_QT;
        }
    } else {
        waylandQtStatus = NOT_WAYLAND;
    }

    // Define status tip for actions
    open_action->setStatusTip(open_action->toolTip());
    about_action->setStatusTip(about_action->toolTip());
    help_action->setStatusTip(help_action->toolTip());
    quit_action->setStatusTip(quit_action->toolTip());
    perspective_action->setStatusTip(perspective_action->toolTip());
    orthographic_action->setStatusTip(orthographic_action->toolTip());
    shaded_action->setStatusTip(shaded_action->toolTip());
    wireframe_action->setStatusTip(wireframe_action->toolTip());
    surfaceangle_action->setStatusTip(surfaceangle_action->toolTip());
    meshlight_action->setStatusTip(meshlight_action->toolTip());
    prefs_action->setStatusTip(prefs_action->toolTip());
    //backdropSettings_action->setStatusTip(backdropSettings_action->toolTip());
    axes_action->setStatusTip(axes_action->toolTip());
    infos_action->setStatusTip(infos_action->toolTip());
    logo_action->setStatusTip(logo_action->toolTip());
    watermark_action->setStatusTip(watermark_action->toolTip());
    invert_zoom_action->setStatusTip(invert_zoom_action->toolTip());
    reload_action->setStatusTip("Reload the file");
    autoreload_action->setStatusTip("Automatically reload file on file change");
    save_screenshot_action->setStatusTip(save_screenshot_action->toolTip());
    hide_menuBar_action->setStatusTip(hide_menuBar_action->toolTip());
    resetTransformOnLoadAction->setStatusTip(resetTransformOnLoadAction->toolTip());
    setGLSizeAction->setStatusTip(setGLSizeAction->toolTip());
    recent_files_clear_action->setStatusTip(recent_files_clear_action->toolTip());
    if (waylandQtStatus == WAYLAND_OLD_QT) {
        fullscreen_action->setToolTip("Fullscreen deactivated with wayland platform and Qt lower than 6.3.0");
        fullscreen_action->setStatusTip("Fullscreen deactivated with wayland platform and Qt lower than 6.3.0. "
                                        "Look at \"Known Issues\" in Help.");
    } else if (waylandQtStatus == WAYLAND_RECENT_QT) {
        fullscreen_action->setToolTip("Fullscreen (not guaranteed with wayland platform).");
        fullscreen_action->setStatusTip("Fullscreen (not guaranteed with wqayland platform). "
                                        "Look at \"Known Issues\" in Help.");
    } else {
        fullscreen_action->setStatusTip(fullscreen_action->toolTip());
    }

    setWindowTitle("fstl-e " FSTLE_VERSION);
    setWindowIcon(QIcon(":/qt/icons/fstl-e_64x64.png"));
    setAcceptDrops(true);


    // Behavior :
    // If FSTLE_GL_BACKEND environment is set to es, will request OpenGL ES
    // otherwise will request OpenGL
    // If the requested backend is available use it
    // If the requested backend is not available, try to use the other one
    // If none is available will stop.
    qDebug().noquote() << QString("fstl-e run with OpenGL %1.%2 and OpenGL ES %3.%4")
                              .arg(minRenderVersion[QSurfaceFormat::OpenGL].first)
                              .arg(minRenderVersion[QSurfaceFormat::OpenGL].second)
                              .arg(minRenderVersion[QSurfaceFormat::OpenGLES].first)
                              .arg(minRenderVersion[QSurfaceFormat::OpenGLES].second);
    qDebug() << "It will first try OpenGL, then OpenGL ES";
    qDebug() << "If FSTLE_GL_BACKEND environment is set to es, it will try OpenGL ES first.";
    qDebug() << "If will use the first one available.";
    qDebug() << "If none is available will stop.";
    QByteArray v = qgetenv("FSTLE_GL_BACKEND").toLower();
    QSurfaceFormat::RenderableType requested =
        (v == "es") ? QSurfaceFormat::OpenGLES : QSurfaceFormat::OpenGL;

    QSurfaceFormat::RenderableType actual = resolveRenderable(requested);
    QSurfaceFormat fmt = prepareFormat(actual);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    // Define this format to be the default
    QSurfaceFormat::setDefaultFormat(fmt);

    // Canvas will use this format and will add multisampling
    canvas = new Canvas(fmt, this);
    setCentralWidget(canvas);
    canvas->update();

    statusBar = new QStatusBar;

    //meshlightprefs = new ShaderLightPrefs(this, canvas);
    //backdropsettingsdialog = new BackdropSettingsDialog(this, canvas);
    settingsDialog = new SettingsDialog(this,canvas);

    speedMouseDialog = new SpeedMouseDialog(this, canvas, statusBar);

    QObject::connect(watcher, &QFileSystemWatcher::fileChanged,
                     this, &Window::on_watched_change);

    //open_action->setShortcut(QKeySequence::Open);
    open_action->setShortcut(shortcutOpen);
    open_action->setIcon(QIcon(":/qt/icons/document-open.png"));
    QObject::connect(open_action, &QAction::triggered,
                     this, &Window::on_open);
    this->addAction(open_action);

    //quit_action->setShortcut(QKeySequence::Quit);
    quit_action->setShortcut(shortcutQuit);
    quit_action->setIcon(QIcon(":/qt/icons/exit.png"));
    QObject::connect(quit_action, &QAction::triggered,
                     this, &Window::close);
    this->addAction(quit_action);

    autoreload_action->setCheckable(true);
    autoreload_action->setIcon(QIcon(":/qt/icons/auto_refresh.png"));
    QObject::connect(autoreload_action, &QAction::triggered,
            this, &Window::on_autoreload_triggered);

    //reload_action->setShortcut(QKeySequence::Refresh);
    reload_action->setShortcut(shortcutReload);
    reload_action->setIcon(QIcon(":/qt/icons/view-refresh.png"));
    this->addAction(reload_action);
    reload_action->setEnabled(false);
    QObject::connect(reload_action, &QAction::triggered,
                     this, &Window::on_reload);


    about_action->setIcon(QIcon(":/qt/icons/fstl-e_64x64.png"));
    QObject::connect(about_action, &QAction::triggered,
                     this, &Window::on_about);

    help_action->setIcon(QIcon(":/qt/icons/help-browser.png"));
    help_action->setShortcut(shortcutHelp);
    this->addAction(help_action);
    connect(help_action,SIGNAL(triggered()),this,SLOT(on_help()));

    QObject::connect(recent_files_clear_action, &QAction::triggered,
                     this, &Window::on_clear_recent);
    QObject::connect(recent_files_group, &QActionGroup::triggered,
                     this, &Window::on_load_recent);

    save_screenshot_action->setCheckable(false);
    save_screenshot_action->setShortcut(shortcutScreenshot);
    save_screenshot_action->setIcon(QIcon(":/qt/icons/screenshot.png"));
    this->addAction(save_screenshot_action);
    QObject::connect(save_screenshot_action, &QAction::triggered,
        this, &Window::on_save_screenshot);

    rebuild_recent_files();

    // file_menu declared at the beginning of the constructor
    // wayland needs file_menu to be the parent of recent_files
    file_menu->addAction(open_action);
    file_menu->addMenu(recent_files);
    file_menu->addSeparator();
    file_menu->addAction(reload_action);
    file_menu->addAction(autoreload_action);
    file_menu->addAction(save_screenshot_action);
    file_menu->addAction(quit_action);

    auto view_menu = menuBar()->addMenu("View");
    view_menu->addAction(prefs_action);
    prefs_action->setShortcut(shortcutDrawModeSettings);
    prefs_action->setIcon(QIcon(":/qt/icons/preferences-system.png"));
    this->addAction(prefs_action);
    prefs_action->setEnabled(true);
    QObject::connect(prefs_action, &QAction::triggered, this, &Window::on_prefs);

    projection_menu = view_menu->addMenu("Projection");
    projection_menu->addAction(perspective_action);
    perspective_action->setIcon(QIcon(":/qt/icons/perspective.png"));
    projection_menu->addAction(orthographic_action);
    orthographic_action->setIcon(QIcon(":/qt/icons/orthographic.png"));
    auto projections = new QActionGroup(projection_menu);
    for (auto p : {perspective_action, orthographic_action})
    {
        projections->addAction(p);
        p->setCheckable(true);
    }
    projections->setExclusive(true);
    QObject::connect(projections, &QActionGroup::triggered,
                     this, &Window::on_projection);

    defaultViewMenu = view_menu->addMenu("Default load view");
    QAction* default1ViewAction = new QAction(QIcon(":/qt/icons/default_1_64x64.png"),"Default 1");
    default1ViewAction->setStatusTip("Define default load view model 1");
    QAction* default2ViewAction = new QAction(QIcon(":/qt/icons/default_2_64x64.png"),"Default 2");
    default2ViewAction->setStatusTip("Define default load view model 2");
    QAction* default3ViewAction = new QAction(QIcon(":/qt/icons/default_3_64x64.png"),"Default 3");
    default3ViewAction->setStatusTip("Define default load view model 3");
    defaultViewMenu->addAction(default1ViewAction);
    defaultViewMenu->addAction(default2ViewAction);
    defaultViewMenu->addAction(default3ViewAction);
    defaultViewAction = new QActionGroup(defaultViewMenu);
    for (QAction* p : {default1ViewAction, default2ViewAction, default3ViewAction}) {
        defaultViewAction->addAction(p);
        p->setCheckable(true);
    }
    defaultViewAction->setExclusive(true);
    QObject::connect(defaultViewAction, &QActionGroup::triggered,
                     this, &Window::on_defaultView);

    draw_menu = view_menu->addMenu("Draw Mode");
    draw_menu->addAction(shaded_action);
    draw_menu->addAction(wireframe_action);
    draw_menu->addAction(surfaceangle_action);
    draw_menu->addAction(meshlight_action);
    shaded_action->setIcon(QIcon(":/qt/icons/sphere_shader1.png"));
    wireframe_action->setIcon(QIcon(":/qt/icons/sphere_shader2.png"));
    surfaceangle_action->setIcon(QIcon(":/qt/icons/sphere_shader3.png"));
    meshlight_action->setIcon(QIcon(":/qt/icons/sphere_shader4.png"));
    auto drawModes = new QActionGroup(draw_menu);
    for (auto p : {shaded_action, wireframe_action, surfaceangle_action, meshlight_action})
    {
        drawModes->addAction(p);
        p->setCheckable(true);
    }
    drawModes->setExclusive(true);
    QObject::connect(drawModes, &QActionGroup::triggered,
                     this, &Window::on_drawMode);


    // view_menu->addAction(backdropSettings_action);
    // backdropSettings_action->setShortcut(shortcutBackdropSettings);
    // backdropSettings_action->setIcon(QIcon(":/qt/icons/backdrop-settings.png"));
    // this->addAction(backdropSettings_action);
    // QObject::connect(backdropSettings_action, &QAction::triggered, this, &Window::on_backdropSettings);

    view_menu->addAction(axes_action);
    axes_action->setCheckable(true);
    axes_action->setShortcut(shortcutDrawAxes);
    axes_action->setIcon(QIcon(":/qt/icons/benchy_rules_64.png"));
    this->addAction(axes_action);
    QObject::connect(axes_action, &QAction::toggled,
            this, &Window::on_drawAxes);
    view_menu->addAction(infos_action);
    infos_action->setCheckable(true);
    infos_action->setShortcut(shortcutDrawInfos);
    infos_action->setIcon(QIcon(":/qt/icons/information_64x64.png"));
    this->addAction(infos_action);
    QObject::connect(infos_action, &QAction::toggled,this,&Window::on_drawInfos);

    view_menu->addAction((logo_action));
    logo_action->setCheckable(true);
    logo_action->setShortcut(shortcutDrawLogo);
    logo_action->setIcon(QIcon(":/qt/icons/draw_logo_64x64.png"));
    this->addAction(logo_action);
    QObject::connect(logo_action, &QAction::toggled,this,&Window::on_drawLogo);

    view_menu->addAction((watermark_action));
    watermark_action->setCheckable(true);
    watermark_action->setShortcut(shortcutDrawWatermark);
    watermark_action->setIcon(QIcon(":/qt/icons/draw_watermark_64x64.png"));
    this->addAction(watermark_action);
    QObject::connect(watermark_action, &QAction::toggled,this,&Window::on_drawWatermark);

    view_menu->addAction(invert_zoom_action);
    invert_zoom_action->setCheckable(true);
    invert_zoom_action->setIcon(QIcon(":/qt/icons/invert_zoom.png"));
    QObject::connect(invert_zoom_action, &QAction::triggered,
            this, &Window::on_invertZoom);

    view_menu->addAction(resetTransformOnLoadAction);
    resetTransformOnLoadAction->setCheckable(true);
    resetTransformOnLoadAction->setIcon(QIcon(":/qt/icons/reset_rotation_on_load.png"));
    QObject::connect(resetTransformOnLoadAction, &QAction::triggered,
            this, &Window::on_resetTransformOnLoad);

    view_menu->addAction(hide_menuBar_action);
    hide_menuBar_action->setShortcut(shortcutHideMenuBar);
    hide_menuBar_action->setCheckable(true);
    QObject::connect(hide_menuBar_action, &QAction::toggled,
            this, &Window::on_hide_menuBar);
    // To have the shortcut work without the menu
    this->addAction(hide_menuBar_action);

    view_menu->addAction(fullscreen_action);
    fullscreen_action->setShortcut(shortcutFullscreen);
    fullscreen_action->setIcon(QIcon(":/qt/icons/view-fullscreen.png"));
    fullscreen_action->setCheckable(true);
    if (waylandQtStatus != WAYLAND_OLD_QT) {
        QObject::connect(fullscreen_action, &QAction::toggled,
            this, &Window::on_fullscreen);
    } else {
        fullscreen_action->setDisabled(true);
    }
    this->addAction(fullscreen_action);

    QMenu *resolutionMenu = view_menu->addMenu("Set Viewport Size");
    resolutionMenu->setIcon(QIcon(":/qt/icons/resolution_1_32.png"));
    resolutionMenu->menuAction()->setIconVisibleInMenu(true);
    QActionGroup* groupResolution = new QActionGroup(resolutionMenu);

    QAction *quatreTiers = new QAction("-- 4:3",this);
    quatreTiers->setDisabled(true);
    resolutionMenu->addAction(quatreTiers);
    QAction *setResolution0Action = new QAction("640 x 480  (VGA)",this);
    resolutionMenu->addAction(setResolution0Action);
    groupResolution->addAction(setResolution0Action);

    QAction *setResolution1Action = new QAction("768 x 576  (PAL)",this);
    resolutionMenu->addAction(setResolution1Action);
    groupResolution->addAction(setResolution1Action);

    QAction *setResolution2Action = new QAction("800 x 600  (SVGA)",this);
    resolutionMenu->addAction(setResolution2Action);
    groupResolution->addAction(setResolution2Action);

    QAction *setResolution3Action = new QAction("1024 x 768 (XGA)",this);
    resolutionMenu->addAction(setResolution3Action);
    groupResolution->addAction(setResolution3Action);

    QAction *seizeNeuf = new QAction("-- 16:9",this);
    seizeNeuf->setDisabled(true);
    resolutionMenu->addAction(seizeNeuf);

    QAction *setResolution4Action = new QAction("800 x 480  (WVGA)",this);
    resolutionMenu->addAction(setResolution4Action);
    groupResolution->addAction(setResolution4Action);

    QAction *setResolution5Action = new QAction("1024 x 576 (16:9 PAL)",this);
    resolutionMenu->addAction(setResolution5Action);
    groupResolution->addAction(setResolution5Action);

    QAction *setResolution6Action = new QAction("1280 x 720 (HD720)",this);
    resolutionMenu->addAction(setResolution6Action);
    groupResolution->addAction(setResolution6Action);

    QAction *setResolution7Action = new QAction("1920 x 1080 (HD1080)",this);
    resolutionMenu->addAction(setResolution7Action);
    groupResolution->addAction(setResolution7Action);

    resolutionMenu->addSeparator();

//    QAction *setCustomResolutionAction = new QAction("Custom Resolution",this);
//    //connect(setCustomResolutionAction,SIGNAL(triggered(bool)),this,SLOT(setCustomResolution()));
//    resolutionMenu->addAction(setCustomResolutionAction);

    connect(groupResolution,SIGNAL(triggered(QAction*)),this,SLOT(setViewportSize(QAction*)));

    centerAction = new QAction("Center View");
    centerAction->setStatusTip(centerAction->toolTip());
    centerAction->setShortcut(shortcutCenterView);
    centerAction->setIcon(QIcon(":/qt/icons/center_64x64.png"));
    centerAction->setCheckable(false);
    this->addAction(centerAction);
    view_menu->addAction(centerAction);
    QObject::connect(centerAction, &QAction::triggered,
                     this, &Window::on_centerView);


    QMenu *applyViewMenu = view_menu->addMenu("Apply Specific View");
    applyViewMenu->setIcon(QIcon(":/qt/icons/eye_64x64.png"));
    applyViewMenu->menuAction()->setIconVisibleInMenu(true);
    QActionGroup* groupApplyViewAction = new QActionGroup(applyViewMenu);

    applyDefaultViewAction = new QAction("Default View");
    applyDefaultViewAction->setStatusTip(applyDefaultViewAction->toolTip());
    applyDefaultViewAction->setIcon(defaultViewMenu->icon());
    applyDefaultViewAction->setShortcut(shortcutDefaultView);
    this->addAction(applyDefaultViewAction);
    applyViewMenu->addAction(applyDefaultViewAction);
    groupApplyViewAction->addAction(applyDefaultViewAction);

    QAction* applyTopViewAction = new QAction("Top View");
    applyTopViewAction->setStatusTip(applyTopViewAction->toolTip());
    applyTopViewAction->setIcon(QIcon(":/qt/icons/top_XY_64x64.png"));
    applyTopViewAction->setShortcut(shortcutTopView);
    this->addAction(applyTopViewAction);
    applyViewMenu->addAction(applyTopViewAction);
    groupApplyViewAction->addAction(applyTopViewAction);

    QAction* applyBottomViewAction = new QAction("Bottom View");
    applyBottomViewAction->setStatusTip(applyBottomViewAction->toolTip());
    applyBottomViewAction->setIcon(QIcon(":/qt/icons/bottom_X-Y_64x64.png"));
    applyBottomViewAction->setShortcut(shortcutBottomView);
    this->addAction(applyBottomViewAction);
    applyViewMenu->addAction(applyBottomViewAction);
    groupApplyViewAction->addAction(applyBottomViewAction);

    QAction* applyFrontViewAction = new QAction("Front View");
    applyFrontViewAction->setStatusTip(applyFrontViewAction->toolTip());
    applyFrontViewAction->setIcon(QIcon(":/qt/icons/front_XZ_64x64.png"));
    applyFrontViewAction->setShortcut(shortcutFrontView);
    this->addAction(applyFrontViewAction);
    applyViewMenu->addAction(applyFrontViewAction);
    groupApplyViewAction->addAction(applyFrontViewAction);

    QAction* applyRearViewAction = new QAction("Rear View");
    applyRearViewAction->setStatusTip(applyRearViewAction->toolTip());
    applyRearViewAction->setIcon(QIcon(":/qt/icons/rear_-XZ_64x64.png"));
    applyRearViewAction->setShortcut(shortcutRearView);
    this->addAction(applyRearViewAction);
    applyViewMenu->addAction(applyRearViewAction);
    groupApplyViewAction->addAction(applyRearViewAction);

    QAction* applyLeftViewAction = new QAction("Left View");
    applyLeftViewAction->setStatusTip(applyLeftViewAction->toolTip());
    applyLeftViewAction->setIcon(QIcon(":/qt/icons/left_-YZ_64x64.png"));
    applyLeftViewAction->setShortcut(shortcutLeftView);
    this->addAction(applyLeftViewAction);
    applyViewMenu->addAction(applyLeftViewAction);
    groupApplyViewAction->addAction(applyLeftViewAction);

    QAction* applyRightViewAction = new QAction("Right View");
    applyRightViewAction->setStatusTip(applyRightViewAction->toolTip());
    applyRightViewAction->setIcon(QIcon(":/qt/icons/right_YZ_64x64.png"));
    applyRightViewAction->setShortcut(shortcutRightView);
    this->addAction(applyRightViewAction);
    applyViewMenu->addAction(applyRightViewAction);
    groupApplyViewAction->addAction(applyRightViewAction);

    connect(groupApplyViewAction,SIGNAL(triggered(QAction*)),this,SLOT(onApplyView(QAction*)));


    QMenu *msaaMenu = view_menu->addMenu("Anti-aliasing");
    msaaMenu->setIcon(QIcon(":/qt/icons/antialiasing.png"));
    msaaMenu->menuAction()->setIconVisibleInMenu(true);
    QActionGroup* groupMsaaAction = new QActionGroup(msaaMenu);
    QAction* noMsaaAction = new QAction("No AA");
    noMsaaAction->setData(-1);
    QAction* msaa2Action = new QAction("2x");
    msaa2Action->setData(2);
    QAction* msaa4Action = new QAction("4x");
    msaa4Action->setData(4);
    QAction* msaa8Action = new QAction("8x");
    msaa8Action->setData(8);
    groupMsaaAction->setExclusive(true);
    for (QAction* p : {noMsaaAction, msaa2Action, msaa4Action, msaa8Action})
    {
        msaaMenu->addAction(p);
        groupMsaaAction->addAction(p);
        p->setCheckable(true);
    }
    // Find msaa value and set action
    int currentMsaa = canvas->getMsaa();
    for (QAction* p : groupMsaaAction->actions()) {
        if (p->data().toInt()==currentMsaa) {
            p->setChecked(true);
            break;
        }
    }
    // do the work
    connect(groupMsaaAction,SIGNAL(triggered(QAction*)),this,SLOT(onMsaaAction(QAction*)));

    auto tools_menu = menuBar()->addMenu("Tools");
    tools_menu->addAction(measure_action);
    measure_action->setCheckable(true);
    measure_action->setShortcut(shortcutMeasure);
    measure_action->setIcon(QIcon(":/qt/icons/measure.png"));
    measure_action->setToolTip("Measure Distance (D)");
    measure_action->setStatusTip("Click two points to measure their distance. Leaving the tool removes all measurements");
    this->addAction(measure_action);
    QObject::connect(measure_action, &QAction::toggled, this, &Window::on_measure);

    tools_menu->addSeparator();
    tools_menu->addAction(section_action);
    section_action->setCheckable(true);
    section_action->setShortcut(shortcutSection);
    section_action->setIcon(QIcon(":/qt/icons/section.png"));
    section_action->setToolTip("Section View (E)");
    section_action->setStatusTip("Cut the model with planes, drag a plane to move it");
    this->addAction(section_action);
    QObject::connect(section_action, &QAction::toggled, this, &Window::on_section);

    const char* axisNames[] = {"X", "Y", "Z"};
    for (int i = 0; i < 3; i++) {
        QAction* a = new QAction(QString("%1 Plane").arg(axisNames[i]), this);
        a->setCheckable(true);
        a->setShortcut(shortcutPlane[i]);
        a->setIcon(QIcon(QString(":/qt/icons/plane_%1.png").arg(QString(axisNames[i]).toLower())));
        a->setToolTip(QString("%1 Section Plane (%1)").arg(axisNames[i]));
        a->setStatusTip(QString("Add or remove the section plane across the %1 axis").arg(axisNames[i]));
        tools_menu->addAction(a);
        this->addAction(a);
        // triggered and not toggled: setChecked must not call back
        QObject::connect(a, &QAction::triggered, this, [this, i](bool d) { canvas->set_sectionPlane(i, d); });
        plane_actions[i] = a;
    }

    flip_action = new QAction("Flip Hidden Side", this);
    flip_action->setShortcut(shortcutFlip);
    flip_action->setIcon(QIcon(":/qt/icons/flip.png"));
    flip_action->setToolTip("Flip Hidden Side (V)");
    flip_action->setStatusTip("Hide the other side of the active section plane");
    tools_menu->addAction(flip_action);
    this->addAction(flip_action);
    QObject::connect(flip_action, &QAction::triggered, this, [this] { canvas->flip_section(); });

    ghost_action = new QAction("Show Hidden Part", this);
    ghost_action->setCheckable(true);
    ghost_action->setShortcut(shortcutGhost);
    ghost_action->setIcon(QIcon(":/qt/icons/ghost.png"));
    ghost_action->setToolTip("Show Hidden Part (G)");
    ghost_action->setStatusTip("Show the cut away part as a ghost");
    tools_menu->addAction(ghost_action);
    this->addAction(ghost_action);
    QObject::connect(ghost_action, &QAction::toggled, this, [this](bool d) { canvas->set_sectionGhost(d); });


    auto help_menu = menuBar()->addMenu("Help");
    help_menu->addAction(about_action);
    help_menu->addAction(help_action);

    // Toolbar
    // First group
    windowToolBar = new QToolBar;

    // menu indicator is missing with some themes
    // This ensure it will be drawn
    windowToolBar->setStyleSheet(R"(
        QToolBar QToolButton::menu-indicator {
            width: 10px;
            height: 6px;
        })");

    windowToolBar->addAction(quit_action);
    windowToolBar->addAction(open_action);
    windowToolBar->addAction(reload_action);
    windowToolBar->addAction(autoreload_action);

    // preferences button here
    windowToolBar->addSeparator();
    windowToolBar->addAction(prefs_action);

    // Second group
    QToolButton* msaaButton = new QToolButton;
    msaaButton->setPopupMode(QToolButton::InstantPopup);
    msaaButton->setMenu(msaaMenu);
    msaaButton->setIcon(msaaMenu->icon());
    msaaButton->setToolTip(msaaMenu->title());
    msaaButton->setFocusPolicy(Qt::NoFocus); // we do not want the button to have keyboard focus
    msaaButton->setStatusTip(msaaButton->toolTip()+QString(" (applicable on restart)"));
    windowToolBar->addWidget(msaaButton);


    projectionButton = new QToolButton;
    projectionButton->setPopupMode(QToolButton::InstantPopup);
    projectionButton->setMenu(projection_menu);
    projectionButton->setFocusPolicy(Qt::NoFocus); // we do not want the button to have keyboard focus
    windowToolBar->addWidget(projectionButton);

    defaultViewButton = new QToolButton;
    defaultViewButton->setPopupMode(QToolButton::InstantPopup);
    defaultViewButton->setMenu(defaultViewMenu);
    defaultViewButton->setFocusPolicy(Qt::NoFocus);
    windowToolBar->addWidget(defaultViewButton);

    shaderButton = new QToolButton;
    shaderButton->setPopupMode(QToolButton::InstantPopup);
    shaderButton->setMenu(draw_menu);
    shaderButton->setFocusPolicy(Qt::NoFocus); // we do not want the button to have keyboard focus
    windowToolBar->addWidget(shaderButton);

    //windowToolBar->addAction(backdropSettings_action);

    windowToolBar->addAction(axes_action);
    windowToolBar->addAction(infos_action);
    windowToolBar->addAction(logo_action);
    windowToolBar->addAction(watermark_action);
    windowToolBar->addAction(invert_zoom_action);
    windowToolBar->addAction(resetTransformOnLoadAction);

    windowToolBar->addSeparator();
    // Third group

    QToolButton* viewportSizeButton = new QToolButton;
    viewportSizeButton->setPopupMode(QToolButton::InstantPopup);
    viewportSizeButton->setMenu(resolutionMenu);
    viewportSizeButton->setIcon(resolutionMenu->icon());
    viewportSizeButton->setToolTip(resolutionMenu->title());
    viewportSizeButton->setFocusPolicy(Qt::NoFocus); // we do not want the button to have keyboard focus
    viewportSizeButton->setStatusTip(viewportSizeButton->toolTip());
    windowToolBar->addWidget(viewportSizeButton);

    windowToolBar->addAction(centerAction);

    QToolButton* applyViewButton = new QToolButton;
    applyViewButton->setPopupMode(QToolButton::InstantPopup);
    applyViewButton->setMenu(applyViewMenu);
    applyViewButton->setIcon(applyViewMenu->icon());
    applyViewButton->setToolTip(applyViewMenu->title());
    applyViewButton->setFocusPolicy(Qt::NoFocus); // we do not want the button to have keyboard focus
    applyViewButton->setStatusTip(applyViewButton->toolTip());
    windowToolBar->addWidget(applyViewButton);



    windowToolBar->addAction(save_screenshot_action);
    windowToolBar->addAction(fullscreen_action);

    windowToolBar->addSeparator();

    //
    speedMouseButton = new QToolButton;
    speedMouseButton->setIcon(QIcon(":/qt/icons/speed_mouse_64x64.png"));
    speedMouseButton->setToolTip("Toggle mouse speed adjustment");
    speedMouseButton->setStatusTip(speedMouseButton->toolTip());
    speedMouseButton->setFocusPolicy(Qt::NoFocus);
    windowToolBar->addWidget(speedMouseButton);
    connect(speedMouseButton,SIGNAL(clicked(bool)),this,SLOT(onSpeedMouseButton()));

    windowToolBar->addSeparator();
    // Fourth group: the tools
    windowToolBar->addAction(measure_action);
    windowToolBar->addAction(section_action);
    // The section buttons are inserted here while in section view
    sectionToolsEnd = windowToolBar->addSeparator();
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    windowToolBar->addWidget(spacer);
    windowToolBar->addAction(help_action);


    this->addToolBar(windowToolBar);
    QObject::connect(canvas, &Canvas::sectionChanged, this, &Window::update_section_actions);
    update_section_actions();

    // Add an icon to the filename for DnD
    QLabel* labelMsaa = new QLabel;
    int msaaValue = canvas->getMsaa();
    QString labelMsaaText = msaaValue == -1 ? QString("AA:Off") : QString("AA:%1x").arg(msaaValue);
    labelMsaa->setText(labelMsaaText);
    labelMsaa->setStatusTip("Current Anti-Aliasing status");

    filenameStatusLabel = new QLabel("File:none");
    filenameStatusLabel->setStatusTip("Current file (click and hold to drop to another application)");

    QFrame* boxDnd = new QFrame;
    boxDnd->setFrameStyle(QFrame::Panel|QFrame::Raised);
    boxDnd->setLayout(new QHBoxLayout);
    boxDnd->layout()->setContentsMargins(0,0,0,0);
    QLabel* icDnd = new QLabel;
    icDnd->setPixmap(QPixmap(":/qt/icons/dnd_22.png"));
    boxDnd->layout()->addWidget(icDnd);
    boxDnd->layout()->addWidget(filenameStatusLabel);

    statusBar->addPermanentWidget(boxDnd);
    statusBar->addPermanentWidget(labelMsaa);

    // To avoid problem with DnD under KDE
    QList<QWidget*> statusBarWidgets = {statusBar, boxDnd, icDnd, filenameStatusLabel, labelMsaa};
    for (QWidget* w : statusBarWidgets) {
        w->setProperty("_kde_no_window_grab", true);
    }

    this->setStatusBar(statusBar);

    load_persist_settings();
    //settingsDialog->show();
}

void Window::load_persist_settings(){
    QSettings settings;
    bool invert_zoom = settings.value(INVERT_ZOOM_KEY, false).toBool();
    canvas->invert_zoom(invert_zoom);
    invert_zoom_action->setChecked(invert_zoom);

    bool resetTransformOnLoad = settings.value(RESET_TRANSFORM_ON_LOAD_KEY, true).toBool();
    canvas->setResetTransformOnLoad(resetTransformOnLoad);
    resetTransformOnLoadAction->setChecked(resetTransformOnLoad);

    autoreload_action->setChecked(settings.value(AUTORELOAD_KEY, true).toBool());

    bool draw_axes = settings.value(DRAW_AXES_KEY, false).toBool();
    canvas->draw_axes(draw_axes);
    axes_action->setChecked(draw_axes);

    bool draw_infos = settings.value(DRAW_INFOS_KEY, false).toBool();
    canvas->draw_infos(draw_infos);
    infos_action->setChecked(draw_infos);

    // TODO : yes/no/custom logo/resize etc
    bool draw_logo = settings.value(DRAW_LOGO_KEY,false).toBool();
    canvas->draw_logo(draw_logo);
    logo_action->setChecked(draw_logo);

    // TODO : yes/no/custom image/custom text
    bool draw_watermark = settings.value(DRAW_WATERMARK_KEY,false).toBool();
    canvas->draw_watermark(draw_watermark);
    watermark_action->setChecked(draw_watermark);


    QString projection = settings.value(PROJECTION_KEY, "perspective").toString();
    QAction* currentProjection;
    if(projection == "perspective"){
        canvas->view_perspective(Canvas::P_PERSPECTIVE, false);
        currentProjection = perspective_action;
    }else{
        canvas->view_perspective(Canvas::P_ORTHOGRAPHIC, false);
        currentProjection = orthographic_action;
    }
    currentProjection->setChecked(true);
    on_projection(currentProjection);

    QString defaultView = canvas->getDefaultView();
    for (QAction* a: defaultViewAction->actions()) {
        if (a->text().toLower() == defaultView.toLower()) {
            a->setChecked(true);
            on_defaultView(a);
            break;
        }
    }

    DrawMode draw_mode = (DrawMode)settings.value(DRAW_MODE_KEY, meshlight).toInt();

    if(draw_mode >= DRAWMODECOUNT)
    {
        draw_mode = shaded;
    }
    dm_acts = {shaded_action, wireframe_action, surfaceangle_action, meshlight_action};
    dm_acts[draw_mode]->setChecked(true);
    on_drawMode(dm_acts[draw_mode]);

    // menu bar
    bool hideMenu = settings.value(HIDE_MENU_BAR, false).toBool();
    hide_menuBar_action->blockSignals(true);
    hide_menuBar_action->setChecked(hideMenu);
    on_hide_menuBar();
    hide_menuBar_action->blockSignals(false);

    resize(600, 400);
    restoreGeometry(settings.value(WINDOW_GEOM_KEY).toByteArray());
    if (this->isFullScreen()) {
        fullscreen_action->blockSignals(true);
        fullscreen_action->setChecked(true);
        fullscreen_action->blockSignals(false);
    }
 }


 void Window::on_prefs() {
     if (settingsDialog->isVisible()) {
         settingsDialog->hide();
     } else {
         settingsDialog->show();
     }
 }

// void Window::on_drawModePrefs() {
//     // // For now only one draw mode has settings
//     // // when settings for other draw mode will be available
//     // // we will need to check the current mode
//     // if (meshlightprefs->isVisible()) {
//     //     meshlightprefs->hide();
//     // } else {
//     //     meshlightprefs->show();
//     // }
// }

// void Window::on_backdropSettings() {
//     // if (backdropsettingsdialog->isVisible()) {
//     //     backdropsettingsdialog->hide();
//     // } else {
//     //     backdropsettingsdialog->show();
//     // }
// }

void Window::on_open()
{
    QSettings settings;
    QString lastDir = QString();
    QStringList recentFileList = settings.value(RECENT_FILE_KEY).toStringList();
    if (!recentFileList.isEmpty()) {
        lastDir = QFileInfo(recentFileList.at(0)).absoluteDir().absolutePath();
    }

    const QString filename = QFileDialog::getOpenFileName(
                this, "Load .stl file", lastDir, "STL files (*.stl *.STL)");
    if (!filename.isNull())
    {
        load_stl(filename);
    }
}

void Window::on_about()
{
    // to be sure to get canvas context and not default context informations : makeCurrent()/doneCurrent()
    canvas->makeCurrent();
    QString glContext = canvas->context()->isOpenGLES() ? QString("OpenGL ES") : QString("OpenGL");
    QString glVersion = (const char*)canvas->context()->functions()->glGetString(GL_VERSION);
    QString glVendor = (const char*)canvas->context()->functions()->glGetString(GL_VENDOR);
    QString glRenderer = (const char*)canvas->context()->functions()->glGetString(GL_RENDERER);
    GLint samples = 0;
    canvas->context()->functions()->glGetIntegerv(GL_SAMPLES, &samples);
    QString multisamplingString = samples == 0 ? QString("Off") : QString("%1x").arg(samples);
    canvas->doneCurrent();

    QString message = QString("<p align=\"center\">This is <b>fstl-e</b><br>" FSTLE_VERSION "</p>"
                                        "<p>A fast viewer for <code>.stl</code> files.</p>"
                                        "<p>Using Qt %1</p>"
                                        "<p style=\"margin-bottom:0px;\">Current cpu architecture : %2<br>"
                                        "Current platform : %3<br>"
                                        "GL Context : %4</p>"
                                        "<ul style=\"margin-top:0px; margin-bottom:0px;\">"
                                        "<li>Version : %5</li>"
                                        "<li>Vendor : %6</li>"
                                        "<li>Renderer : %7</li>"
                                        "<li>Anti-Aliasing : %8</li>"
                                        "</ul>"
                                        "<p>source code of this version available here :<br>"
                                        "<a href=\"https://github.com/wdaniau/fstl\""
                                        "   style=\"color: #93a1a1;\">https://github.com/wdaniau/fstl</a></p>"
                                        "<font size='medium'>"
                                        "<p>It is a forked version of <b>fstl</b> 0.10.0<br>"
                                        "with some fancy enhancements"
                                        "</p>"
                                        "<p>Original version © 2014-2024 Matthew Keeter<br>"
                                        "<a href=\"https://github.com/fstl-app/fstl\""
                                        "   style=\"color: #93a1a1;\">https://github.com/fstl-app/fstl</a><br>"
                                        "<a href=\"mailto:matt.j.keeter@gmail.com\""
                                        "   style=\"color: #93a1a1;\">matt.j.keeter@gmail.com</a></p>"
                                        "</font>"
                                    ).arg(qVersion())
                                    .arg(QSysInfo::currentCpuArchitecture())
                                    .arg(QGuiApplication::platformName())
                                    .arg(glContext)
                                    .arg(glVersion)
                                    .arg(glVendor)
                                    .arg(glRenderer)
                                    .arg(multisamplingString);
    QMessageBox::about(this, "",message);

}

void Window::on_bad_stl()
{
    QMessageBox::critical(this, "Error",
                          "<b>Error:</b><br>"
                          "This <code>.stl</code> file is invalid or corrupted.<br>"
                          "Please export it from the original source, verify, and retry.");
    load_stl(":/gl/sphere.stl");
    filenameStatusLabel->setText("File:none");
}

void Window::on_empty_mesh()
{
    QMessageBox::critical(this, "Error",
                          "<b>Error:</b><br>"
                          "This file is syntactically correct<br>but contains no triangles.");
    load_stl(":/gl/sphere.stl");
    filenameStatusLabel->setText("File:none");
}

void Window::on_missing_file()
{
    QMessageBox::critical(this, "Error",
                          "<b>Error:</b><br>"
                          "The target file is missing.<br>");
    load_stl(":/gl/sphere.stl");
    filenameStatusLabel->setText("File:none");
}

void Window::enable_open()
{
    open_action->setEnabled(true);
}

void Window::disable_open()
{
    open_action->setEnabled(false);
}

void Window::set_watched(const QString& filename)
{
    const auto files = watcher->files();
    if (files.size())
    {
        watcher->removePaths(watcher->files());
    }
    watcher->addPath(filename);

    QSettings settings;
    auto recent = settings.value(RECENT_FILE_KEY).toStringList();
    const auto f = QFileInfo(filename).absoluteFilePath();
    recent.removeAll(f);
    recent.prepend(f);
    while (recent.size() > MAX_RECENT_FILES)
    {
        recent.pop_back();
    }
    settings.setValue(RECENT_FILE_KEY, recent);
    rebuild_recent_files();
}

void Window::on_projection(QAction* proj)
{
    if (proj == perspective_action)
    {
        canvas->view_perspective(Canvas::P_PERSPECTIVE, true);
        QSettings().setValue(PROJECTION_KEY, "perspective");
    }
    else
    {
        canvas->view_perspective(Canvas::P_ORTHOGRAPHIC, true);
        QSettings().setValue(PROJECTION_KEY, "orthographic");
    }
    projection_menu->setIcon(proj->icon());
    projectionButton->setIcon(proj->icon());
    projectionButton->setToolTip(QString("%1 : %2").arg(projection_menu->title()).arg(proj->toolTip()));
    projectionButton->setStatusTip(projectionButton->toolTip());
}

void Window::on_drawMode(QAction* act)
{
    // On mode change hide prefs first
    //meshlightprefs->hide();

    DrawMode mode;
    if (act == shaded_action)
    {
        mode = shaded;
    }
    else if (act == wireframe_action)
    {
        mode = wireframe;
    }
    else if (act == surfaceangle_action)
    {
        mode = surfaceangle;
    }
    else if (act == meshlight_action)
    {
        mode = meshlight;
    }
    canvas->set_drawMode(mode);
    QSettings().setValue(DRAW_MODE_KEY, mode);
    draw_menu->setIcon(act->icon());
    shaderButton->setIcon(act->icon());
    shaderButton->setToolTip(QString("%1 : %2").arg(draw_menu->title()).arg(act->toolTip()));
    shaderButton->setStatusTip(shaderButton->toolTip());
}

void Window::on_defaultView(QAction* view) {
    canvas->setDefaultView(view->text());
    defaultViewMenu->setIcon(view->icon());
    defaultViewButton->setIcon(view->icon());
    defaultViewButton->setToolTip(QString("Default load view : %1").arg(view->toolTip()));
    defaultViewButton->setStatusTip(QString("Default load view : %1").arg(view->toolTip()));
    canvas->setDefaultView(view->text());
    applyDefaultViewAction->setIcon(defaultViewButton->icon());
}

void Window::on_measure(bool d)
{
    canvas->set_measureMode(d);
}

void Window::on_section(bool d)
{
    canvas->set_sectionMode(d);
}

void Window::update_section_actions()
{
    const bool on = section_action->isChecked();
    for (int i = 0; i < 3; i++) {
        plane_actions[i]->setEnabled(on);
        plane_actions[i]->setChecked(canvas->getSection().has(i));
    }
    flip_action->setEnabled(on && canvas->getSection().activeAxis() >= 0);
    ghost_action->setEnabled(on);

    // Removed and inserted: hiding the actions would hide the menu entries too
    if (on != windowToolBar->actions().contains(flip_action)) {
        for (QAction* a : {plane_actions[0], plane_actions[1], plane_actions[2], flip_action, ghost_action}) {
            if (on) {
                windowToolBar->insertAction(sectionToolsEnd, a);
            } else {
                windowToolBar->removeAction(a);
            }
        }
    }
}

void Window::on_drawAxes(bool d)
{
    canvas->draw_axes(d);
    QSettings().setValue(DRAW_AXES_KEY, d);
}

void Window::on_drawInfos(bool d)
{
    canvas->draw_infos(d);
    QSettings().setValue(DRAW_INFOS_KEY, d);
}

void Window::on_drawLogo(bool d) {
    canvas->draw_logo(d);

    QSettings().setValue(DRAW_LOGO_KEY, d);
}

void Window::on_drawWatermark(bool d) {
    canvas->draw_watermark(d);
    QSettings().setValue(DRAW_WATERMARK_KEY, d);
}

void Window::on_invertZoom(bool d)
{
    canvas->invert_zoom(d);
    QSettings().setValue(INVERT_ZOOM_KEY, d);
}

void Window::on_resetTransformOnLoad(bool d) {
    canvas->setResetTransformOnLoad(d);
    QSettings().setValue(RESET_TRANSFORM_ON_LOAD_KEY, d);
}

void Window::on_watched_change(const QString& filename)
{
    if (autoreload_action->isChecked())
    {
        load_stl(filename, true);
    }
}

void Window::on_autoreload_triggered(bool b)
{
    if (b)
    {
        on_reload();
    }
    QSettings().setValue(AUTORELOAD_KEY, b);
}

void Window::on_clear_recent()
{
    QSettings settings;
    settings.setValue(RECENT_FILE_KEY, QStringList());
    rebuild_recent_files();
}

void Window::on_load_recent(QAction* a)
{
    load_stl(a->data().toString());
}

void Window::on_loaded(const QString& filename)
{
    current_file = QFileInfo(filename).absoluteFilePath();
    QFileInfo fileInfo = QFileInfo(current_file);
    filenameStatusLabel->setText("File:"+fileInfo.fileName());
}

/*
Screenshot

New mechanism to allow
1) Get last screenshot name and set directory
2) if it has a number at the end, increment it, otherwise add a number, then
suggest it as the new file name.

*/
void Window::on_save_screenshot() {
    QImage image = canvas->grabFramebuffer();

    QSettings settings;
    QString lastFile = settings.value(QString("Screenshot/lastFile"),QString()).toString();
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString defaultName = QString("fstl-e_screenshot_001.png");
    QString suggested;

    QString initialPath;
    if (!lastFile.isEmpty()) {
        QFileInfo fi(lastFile);
        QString dir = fi.absolutePath(); // file path without file name
        QString ext = fi.suffix().isEmpty() ? QString("png") : fi.suffix(); // this should not happen but we ensure ext is not empty

        // Add increment
        QRegularExpression re(QString("^(.*?)(\\d+)$")); // try to match number at the end
        QRegularExpressionMatch m = re.match(fi.completeBaseName()); // fi.completeBaseName() -> file name without last extension
        if (m.hasMatch()) {
            QString prefix = m.captured(1);       // before the number
            QString digits = m.captured(2);       // the number
            int width = qMax(3, digits.size());   // we want to write min 3 digits
            int next = digits.toInt() + 1;        // increment
            suggested = prefix + QString::number(next).rightJustified(width, '0'); // 2 -> 002
        } else {
            suggested = fi.completeBaseName() + QString("_001"); // no match means no number at the end of last file so we add one
        }
        suggested += QString(".") + ext;
        // suggested = last file name with increment if it has a number or _001

        // We verify that the directory exists
        // If directory does not exists use default
        const QString baseDir = QDir(dir).exists() ? dir : defaultDir;
        initialPath = QDir(baseDir).filePath(suggested);
    } else {
        // empty last file -> default directory and default name
        initialPath = QDir(defaultDir).filePath(defaultName);
    }
    QString fileName = QFileDialog::getSaveFileName(
        nullptr,
        QString("Save screenshot"),
        initialPath,
        QString("Images (*.png *.jpg *.jpeg);;All files (*.* *)"));

    if (fileName.isEmpty())
        return;   // cancel on QFileDialog

    // Add extension if not present defaulting to png
    const QString suffix = QFileInfo(fileName).suffix().toLower();
    if (QFileInfo(fileName).suffix().isEmpty()) {
        fileName += QString(".png");
    }

    const bool ok = image.save(fileName);
    if(!ok) {
        QMessageBox::warning(this, "Error Saving Image", "Unable to save screen shot image.");
        return;
    }
    settings.setValue(QStringLiteral("Screenshot/lastFile"), fileName);
}

// void Window::on_save_screenshot()
// {
//     const auto image = canvas->grabFramebuffer();
//     auto file_name = QFileDialog::getSaveFileName(
//         this,
//         tr("Save Screenshot Image"),
//         QStandardPaths::standardLocations(QStandardPaths::StandardLocation::PicturesLocation).first(),
//         "Images (*.png *.jpg)");

//     auto get_file_extension = [](const std::string& file_name) -> std::string
//     {
//         const auto location = std::find(file_name.rbegin(), file_name.rend(), '.');
//         if (location == file_name.rend())
//         {
//             return "";
//         }

//         const auto index = std::distance(file_name.rbegin(), location);
//         return file_name.substr(file_name.size() - index);
//     };

//     const auto extension = get_file_extension(file_name.toStdString());
//     if(extension.empty() || (extension != "png" && extension != "jpg"))
//     {
//         file_name.append(".png");
//     }
    
//     const auto save_ok = image.save(file_name);
//     if(!save_ok)
//     {
//         QMessageBox::warning(this, tr("Error Saving Image"), tr("Unable to save screen shot image."));
//     }
// }

void Window::on_hide_menuBar()
{
    menuBar()->setVisible(!hide_menuBar_action->isChecked());
    windowToolBar->setVisible(!hide_menuBar_action->isChecked());
    statusBar->setVisible(!hide_menuBar_action->isChecked());
    QSettings settings;
    settings.setValue(HIDE_MENU_BAR,hide_menuBar_action->isChecked());
}

void Window::rebuild_recent_files()
{
    QSettings settings;
    QStringList files = settings.value(RECENT_FILE_KEY).toStringList();

    const auto actions = recent_files_group->actions();
    for (auto a : actions)
    {
        recent_files_group->removeAction(a);
    }
    recent_files->clear();

    for (auto f : files)
    {
        const auto a = new QAction(f, recent_files);
        a->setData(f);
        recent_files_group->addAction(a);
        recent_files->addAction(a);
    }
    if (files.size() == 0)
    {
        auto a = new QAction("No recent files", recent_files);
        recent_files->addAction(a);
        a->setEnabled(false);
    }
    recent_files->addSeparator();
    recent_files->addAction(recent_files_clear_action);
}

void Window::on_reload()
{
    auto fs = watcher->files();
    if (fs.size() == 1)
    {
        load_stl(fs[0], true);
    }
}


bool Window::load_stl(QString filename, bool is_reload)
{
    if (!open_action->isEnabled())  return false;

    // is it a directory?
    bool isDir = QFileInfo(filename).isDir();
    if (isDir) {
        QDir searchDir = QDir(filename, "*.stl",QDir::SortFlag::DirsFirst | QDir::SortFlag::Name);
        QStringList listFiles = searchDir.entryList();
        if (!listFiles.isEmpty()) {
            filename = filename+"/"+listFiles.at(0);
        }
    }

    canvas->set_status("Loading " + filename);

    Loader* loader = new Loader(this, filename, is_reload);
    connect(loader, &Loader::started,
              this, &Window::disable_open);

    connect(loader, &Loader::got_mesh,
            canvas, &Canvas::load_mesh);
    connect(loader, &Loader::error_bad_stl,
              this, &Window::on_bad_stl);
    connect(loader, &Loader::error_empty_mesh,
              this, &Window::on_empty_mesh);
    connect(loader, &Loader::error_missing_file,
              this, &Window::on_missing_file);

    connect(loader, &Loader::finished,
            loader, &Loader::deleteLater);
    connect(loader, &Loader::finished,
              this, &Window::enable_open);
    connect(loader, &Loader::finished,
            canvas, &Canvas::clear_status);

    if (filename[0] != ':')
    {
        //connect(loader, &Loader::loaded_file,
        //          this, &Window::setWindowTitle);

        connect(loader, &Loader::loaded_file,
                  this, &Window::set_watched);
        connect(loader, &Loader::loaded_file,
                  this, &Window::on_loaded);
        reload_action->setEnabled(true);
    }

    loader->start();
    return true;
}

bool Window::load_lastFile() {
    // Try to load last file
    // if it does not succeed load default
    QSettings settings;
    QString lastFile;
    QStringList recentFileList = settings.value(RECENT_FILE_KEY).toStringList();
    if (!recentFileList.isEmpty()) {
        lastFile = recentFileList.at(0);
        return load_stl(lastFile);
    } else {
        return load_stl(":/gl/sphere.stl");
    }
}

void Window::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        auto urls = event->mimeData()->urls();
        if (urls.size() == 1 && urls.front().path().endsWith(".stl"))
            event->acceptProposedAction();
    }
}

void Window::dropEvent(QDropEvent *event)
{
    load_stl(event->mimeData()->urls().front().toLocalFile());
}

void Window::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && filenameStatusLabel->underMouse() && !current_file.isEmpty()) {
        // we do not want to drop on ourselves
        this->setAcceptDrops(false);
        QDrag* drag = new QDrag(this);
        QMimeData* mimeData = new QMimeData;
        QList<QUrl> urls = QList<QUrl>()<< QUrl::fromLocalFile(current_file);
        mimeData->setUrls(urls);
        drag->setMimeData(mimeData);
        drag->setPixmap(QPixmap(":/qt/icons/fstl-e_64x64.png").scaledToWidth(32));
        // Possibly move source file to the drop destination :-(, but works well on every
        // configurations xcb,wayland,windows
        Qt::DropAction dropAction = drag->exec();
        //qDebug() << dropAction;

        // accept drops again
        this->setAcceptDrops(true);
    }
    QMainWindow::mousePressEvent(event);
}

void Window::resizeEvent(QResizeEvent *event)
{
    QSettings().setValue(WINDOW_GEOM_KEY, saveGeometry());
    if (speedMouseDialog->isVisible()) {
        speedMouseDialog->hide();
    }
    QWidget::resizeEvent(event);
}

void Window::moveEvent(QMoveEvent *event)
{
    QSettings().setValue(WINDOW_GEOM_KEY, saveGeometry());
    if (speedMouseDialog->isVisible()) {
        speedMouseDialog->hide();
    }
    QWidget::moveEvent(event);
}

void Window::sorted_insert(QStringList& list, const QCollator& collator, const QString& value)
{
    int start = 0;
    int end = list.size() - 1;
    int index = 0;
    while (start <= end){
        int mid = (start+end)/2;
        if (list[mid] == value) {
            return;
        }
        int compare = collator.compare(value, list[mid]);
        if (compare < 0) {
            end = mid-1;
            index = mid;
        } else {
            start = mid+1;
            index = start;
        }
    }

    list.insert(index, value);
}

void Window::build_folder_file_list()
{
    QString current_folder_path = QFileInfo(current_file).absoluteDir().absolutePath();
    if (!lookup_folder_files.isEmpty())
    {
        if (current_folder_path == lookup_folder) {
            return;
        }

        lookup_folder_files.clear();
    }
    lookup_folder = current_folder_path;

    QCollator collator;
    collator.setNumericMode(true);

    QDirIterator dirIterator(lookup_folder, QStringList() << "*.stl", QDir::Files | QDir::Readable | QDir::Hidden);
    while (dirIterator.hasNext()) {
        dirIterator.next();

        QString name = dirIterator.fileName();
        sorted_insert(lookup_folder_files, collator, name);
    }
}

QPair<QString, QString> Window::get_file_neighbors()
{
    if (current_file.isEmpty()) {
        return QPair<QString, QString>(QString(), QString());
    }

    build_folder_file_list();

    QFileInfo fileInfo(current_file);

    QString current_dir = fileInfo.absoluteDir().absolutePath();
    QString current_name = fileInfo.fileName();

    QString prev = QString();
    QString next = QString();

    QListIterator<QString> fileIterator(lookup_folder_files);
    while (fileIterator.hasNext()) {
        QString name = fileIterator.next();

        if (name == current_name) {
            if (fileIterator.hasNext()) {
                next = current_dir + QDir::separator() + fileIterator.next();
            }
            break;
        }

        prev = name;
    }

    if (!prev.isEmpty()) {
        prev.prepend(QDir::separator());
        prev.prepend(current_dir);
    }

    return QPair<QString, QString>(prev, next);
}

bool Window::load_prev(void)
{
    QPair<QString, QString> neighbors = get_file_neighbors();
    if (neighbors.first.isEmpty()) {
        return false;
    }

    return load_stl(neighbors.first);
}

bool Window::load_next(void)
{
    QPair<QString, QString> neighbors = get_file_neighbors();
    if (neighbors.second.isEmpty()) {
        return false;
    }

    return load_stl(neighbors.second);
}

void Window::keyPressEvent(QKeyEvent* event)
{
    if (!open_action->isEnabled())
    {
        QMainWindow::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Left)
    {
        load_prev();
        return;
    }
    else if (event->key() == Qt::Key_Right)
    {
        load_next();
        return;
    } else if (event->key() == Qt::Key_Up) {
        cycleShader(true);
        return;
    } else if (event->key() == Qt::Key_Down) {
        cycleShader(false);
        return;
    } else if (event->key() == Qt::Key_Escape && !menuBar()->isVisible()) { // this is if user did not noticed the hide menu key
        hide_menuBar_action->toggle();
        return;
    } else if (event->key() == Qt::Key_Escape && speedMouseDialog->isVisible()) {
        speedMouseDialog->hide();
        return;
    } else if (event->key() == Qt::Key_W) {
        if (dm_acts.at(getCurrentShader()) == meshlight_action) {
            //meshlightprefs->toggleUseWire();
            bool currentState = canvas->getUseWire();
            canvas->setUseWire(currentState?false:true);
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

void Window::on_fullscreen() {
    if (!this->isFullScreen()) {
        this->showFullScreen();
    } else {
        this->showNormal();
    }
}

int Window::getCurrentShader() {
    int shadeNumber = dm_acts.size();
    int current = 0;
    for (int i=0; i<shadeNumber;i++) {
        if (dm_acts.at(i)->isChecked()) {
            current = i;
            break;
        }
    }
    return current;
}

void Window::cycleShader(bool up) {
    int current = getCurrentShader();
    int updown = up ? 1 : -1;
    int nextS = (current + updown) % dm_acts.size();
    nextS = nextS < 0 ? dm_acts.size() - 1 : nextS;
    dm_acts.at(nextS)->setChecked(true);
    on_drawMode(dm_acts.at(nextS));
}


// Resize the widget giving the canvas dimension
// Useful for screenshot of given size.
void Window::setCanvasSize(int w, int h) {
    if (this->isFullScreen()) {
        fullscreen_action->toggle();
    }
    int dw = this->size().width() - canvas->size().width();
    int dh = this->size().height() - canvas->size().height();
    this->resize(w + dw, h + dh);
}

void Window::setViewportSize(QAction* act) {
    QString t = act->text();
    QRegularExpression rx = QRegularExpression("^\\s*(\\d+)\\s*[xX]\\s*(\\d+).*$");
    QRegularExpressionMatch match = rx.match(t);
    QStringList desc = match.capturedTexts();
    int w = desc.at(1).toInt();
    int h = desc.at(2).toInt();
    setCanvasSize(w, h);
}

void Window::on_help() {
    //qDebug() << "help!";
    QMessageBox* helpWin = new QMessageBox(QMessageBox::NoIcon,"Help","",QMessageBox::Ok,this,Qt::Dialog);
    helpWin->setIconPixmap(QPixmap(":/qt/icons/fstl-e_64x64.png"));
    helpWin->setText(""
                     "<h2>Help</h2>"
                     "<ul><li>"
                     "<a href=\"https://github.com/wdaniau/fstl/tree/fstl-e?tab=readme-ov-file#usage\""
                       "   style=\"color: #93a1a1; font-weight: bold;\">Usage</a> (follow link)"
                     "</li>"
                     "<li>"
                     "<a href=\"https://github.com/wdaniau/fstl/tree/fstl-e?tab=readme-ov-file#known-issues\""
                     "   style=\"color: #93a1a1; font-weight: bold;\">Known Issues</a> (follow link)"
                     "</li>"
                     "<li><b>Shortcuts</b></li>"
                     "<ul>"
                     "<li><b>H</b> : Display this help message"
                     "<li><b>Q</b> : Quit"
                     "<li><b>O</b> : Open"
                     "<li><b>R</b> : Reload the file"
                     "<li><b>P</b> : Preferences"
                     "<li><b>A</b> : Draw Axes and Rulers"
                     "<li><b>D</b> : Measure Distance"
                     "<li><b>E</b> : Section View"
                     "<li><b>X, Y, Z</b> : Add or remove a section plane"
                     "<li><b>V</b> : Flip the hidden side of the active section plane"
                     "<li><b>G</b> : Show the cut away part as a ghost"
                     "<li><b>I</b> : Draw Infos"
                     "<li><b>L</b> : Draw Logo"
                     "<li><b>K</b> : Draw Watermark"
                     "<li><b>M</b> : Show/Hide Menu (and Toolbar as well)"
                     "<li><b>S</b> : Save Screenshot"
                     "<li><b>F</b> : Toggle Fullscreen"
                     "<li><b>W</b> : Toggle Wireframe on top of shader (if available)"
                     "<li><b>C</b> : Center View"
                     "<li><b>0-6</b> : Apply Default,Top,Bottom,Front,Rear,Left,Right view"
                     "<li><b>Left Arrow</b> : load previous stl file"
                     "<li><b>Right Arrow</b> : load next stl file"
                     "<li><b>Up Arrow</b> : use next shader"
                     "<li><b>Down Arrow</b> : use previous shader"
                     "</ul></ul>"
                     );
    helpWin->show();

}

void Window::on_centerView() {
    canvas->recenterView();
    canvas->update();
}

void Window::onApplyView(QAction* act) {
    QString t = act->text();
    QRegularExpression rx = QRegularExpression("^\\s*(\\S+)\\s+.*$");
    QRegularExpressionMatch match = rx.match(t);
    QStringList desc = match.capturedTexts();
    QString name = desc.at(1);

    if (name == "Default") {
        for ( QAction* a : defaultViewAction->actions()) {
            if (a->isChecked()) {
                canvas->applyRotation(a->text());
                break;
            }
        }
    } else {
        canvas->applyRotation(name);
    }
    canvas->update();
}


void Window::onSpeedMouseButton() {
    // toggle
    if (speedMouseDialog->isVisible()) {
        speedMouseDialog->hide();
        return;
    }
    // get button geometry and position
    int buttonWidth = speedMouseButton->rect().width();
    int buttonHeight = speedMouseButton->rect().height();
    QPoint dialogPos = speedMouseButton->mapToGlobal(QPoint(0,0));
    // dialogPos is now upper left corner of speedMouseButton
    // in global coordinates for X11 and windows, relative to the mainwindow on Wayland
    // modifying it
    dialogPos.setX(dialogPos.x()+buttonWidth);
    dialogPos.setY(dialogPos.y()+buttonHeight/2);
    // under X11 and windows the move isglobal, relative to the mainwindow under Wayland
    speedMouseDialog->move(dialogPos);
    speedMouseDialog->show();
}

void Window::onMsaaAction(QAction* act) {
    int mssaSetting = act->data().toInt();
    canvas->setMsaa(act->data().toInt());
    QString msaaSettingString = mssaSetting == -1 ? QString("Off\n") : QString("%1x\n").arg(mssaSetting);
    QMessageBox::information(this,"Anti-Aliasing",QString("Anti-Aliasing setting set to : ")
                                                   + msaaSettingString +
                                                    QString("It will take effect on next restart."));
}
