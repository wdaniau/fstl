#ifndef WINDOW_H
#define WINDOW_H

#include <QMainWindow>
#include <QActionGroup>
#include <QFileSystemWatcher>
#include <QCollator>
#include <QToolButton>
#include <QStatusBar>
#include <QLabel>
#include <QSurfaceFormat>

class Canvas;
class ShaderLightPrefs;
class BackdropSettingsDialog;
class SpeedMouseDialog;
class SettingsDialog;

enum WaylandQtStatus {NOT_WAYLAND, WAYLAND_OLD_QT, WAYLAND_RECENT_QT};


class Window : public QMainWindow
{
    Q_OBJECT
public:
    explicit Window(QWidget* parent=0);
    bool load_stl(QString filename, bool is_reload=false);
    bool load_prev(void);
    bool load_next(void);
    bool load_lastFile();
    int getCurrentShader();
    void cycleShader(bool);
    void setCanvasSize(int w, int h);
    QAction* getDrawLogoAction() {
        return logo_action;
    }
    QAction* getDrawWatermarkAction() {
        return watermark_action;
    }

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void resizeEvent(QResizeEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent *event) override;

public slots:
    void on_open();
    void on_about();
    void on_help();
    void on_bad_stl();
    void on_empty_mesh();
    void on_missing_file();

    void enable_open();
    void disable_open();

    void set_watched(const QString& filename);

private slots:
    void on_projection(QAction* proj);
    void on_drawMode(QAction* mode);
    void on_defaultView(QAction* view);
    void on_measure(bool d);
    void on_section(bool d);
    void update_section_actions();
    void on_drawAxes(bool d);
    void on_drawInfos(bool d);
    void on_drawLogo(bool d);
    void on_drawWatermark(bool d);
    void on_invertZoom(bool d);
    void on_resetTransformOnLoad(bool d);
    void on_watched_change(const QString& filename);
    void on_reload();
    void on_autoreload_triggered(bool r);
    void on_clear_recent();
    void on_load_recent(QAction* a);
    void on_loaded(const QString& filename);
    void on_save_screenshot();
    void on_fullscreen();
    void on_hide_menuBar();
    //void on_drawModePrefs();
    //void on_backdropSettings();
    void on_prefs();
    void setViewportSize(QAction* act);
    void on_centerView();
    void onApplyView(QAction* act);
    void onSpeedMouseButton();
    void onMsaaAction(QAction* act);

private:
    void rebuild_recent_files();
    void load_persist_settings();
    void sorted_insert(QStringList& list, const QCollator& collator, const QString& value);
    void build_folder_file_list();
    QPair<QString, QString> get_file_neighbors();

    QAction* const open_action;
    QAction* const about_action;
    QAction* const help_action;
    QAction* const quit_action;
    QAction* const perspective_action;
    QAction* const orthographic_action;
    QAction* const shaded_action;
    QAction* const wireframe_action;
    QAction* const surfaceangle_action;
    QAction* const meshlight_action;
    QAction* const prefs_action;
    //QAction* const backdropSettings_action;
    QAction* const axes_action;
    QAction* const measure_action;
    QAction* const section_action;
    QAction* plane_actions[3];
    QAction* flip_action;
    QAction* ghost_action;
    QAction* const infos_action;
    QAction* const logo_action;
    QAction* const watermark_action;
    QAction* const invert_zoom_action;
    QAction* const reload_action;
    QAction* const autoreload_action;
    QAction* const save_screenshot_action;
    QAction* const hide_menuBar_action;
    QAction* const fullscreen_action;
    QAction* const resetTransformOnLoadAction;
    QAction* const setGLSizeAction;
    QActionGroup* defaultViewAction;
    QAction* centerAction;
    QAction* applyDefaultViewAction;


    QMenu* recent_files;
    QMenu* defaultViewMenu;
    QMenu* draw_menu;
    QToolButton* shaderButton;
    QToolBar* windowToolBar;
    QAction* sectionToolsEnd;    // toolbar position of the section buttons
    QMenu* projection_menu;
    QToolButton* projectionButton;
    QToolButton* defaultViewButton;
    QStatusBar* statusBar;
    QLabel* filenameStatusLabel;
    QToolButton* speedMouseButton;

    QActionGroup* const recent_files_group;
    QAction* const recent_files_clear_action;
    const static int MAX_RECENT_FILES=8;
    const static QString RECENT_FILE_KEY;
    const static QString INVERT_ZOOM_KEY;
    const static QString AUTORELOAD_KEY;
    const static QString DRAW_AXES_KEY;
    const static QString PROJECTION_KEY;
    const static QString DRAW_MODE_KEY;
    const static QString WINDOW_GEOM_KEY;
    const static QString RESET_TRANSFORM_ON_LOAD_KEY;
    const static QString HIDE_MENU_BAR;
    const static QString DRAW_INFOS_KEY;
    const static QString DRAW_LOGO_KEY;
    const static QString DRAW_WATERMARK_KEY;

    const static QKeySequence shortcutOpen;
    const static QKeySequence shortcutReload;
    const static QKeySequence shortcutScreenshot;
    const static QKeySequence shortcutQuit;
    const static QKeySequence shortcutDrawModeSettings;
    const static QKeySequence shortcutBackdropSettings;
    const static QKeySequence shortcutDrawAxes;
    const static QKeySequence shortcutMeasure;
    const static QKeySequence shortcutSection;
    const static QKeySequence shortcutPlane[3];
    const static QKeySequence shortcutFlip;
    const static QKeySequence shortcutGhost;
    const static QKeySequence shortcutHideMenuBar;
    const static QKeySequence shortcutFullscreen;
    const static QKeySequence shortcutHelp;
    const static QKeySequence shortcutDrawInfos;
    const static QKeySequence shortcutDrawLogo;
    const static QKeySequence shortcutDrawWatermark;

    const static QKeySequence shortcutCenterView;
    const static QKeySequence shortcutDefaultView;
    const static QKeySequence shortcutTopView;
    const static QKeySequence shortcutBottomView;
    const static QKeySequence shortcutFrontView;
    const static QKeySequence shortcutRearView;
    const static QKeySequence shortcutLeftView;
    const static QKeySequence shortcutRightView;

    QString current_file;
    QString lookup_folder;
    QStringList lookup_folder_files;
    //bool isWayland;
    WaylandQtStatus waylandQtStatus;

    QFileSystemWatcher* watcher;

    Canvas* canvas;

    //ShaderLightPrefs* meshlightprefs;
    //BackdropSettingsDialog* backdropsettingsdialog;
    SpeedMouseDialog* speedMouseDialog;
    SettingsDialog* settingsDialog;
    QList<QAction*> dm_acts;
};

#endif // WINDOW_H
