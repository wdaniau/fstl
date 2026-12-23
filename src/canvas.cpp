#include <QApplication>
#include <QMouseEvent>

#include <cmath>

#include "canvas.h"
#include "backdrop.h"
#include "axis.h"
#include "glmesh.h"
#include "mesh.h"
#include "picking.h"
#include "addshaderheader.h"

const float Canvas::P_PERSPECTIVE = 0.25f;
const float Canvas::P_ORTHOGRAPHIC = 0.0f;

// Name used in QSettings
const QString Canvas::AMBIENT_COLOR = "ambientColor";
const QString Canvas::AMBIENT_FACTOR = "ambientFactor";
const QString Canvas::DIRECTIVE_COLOR = "directiveColor";
const QString Canvas::DIRECTIVE_FACTOR = "directiveFactor";
const QString Canvas::CURRENT_LIGHT_DIRECTION = "currentLightDirection";
const QString Canvas::USE_WIRE = "useWire";
const QString Canvas::WIRE_WIDTH = "wireWidth";
const QString Canvas::WIRE_COLOR = "wireColor";
const QString Canvas::AB_FACTOR = "abFactor";
const QString Canvas::DEFAULT_VIEW = "defaultView";
const QString Canvas::MSAA = "glMSAA";
const QString Canvas::BACKDROP_TOP_LEFT = "Backdrop/topLeftColor";
const QString Canvas::BACKDROP_TOP_RIGHT = "Backdrop/topRightColor";
const QString Canvas::BACKDROP_BOTTOM_LEFT = "Backdrop/bottomLeftColor";
const QString Canvas::BACKDROP_BOTTOM_RIGHT = "Backdrop/bottomRightColor";
const QString Canvas::BACKDROP_PRESET_INDEX = "Backdrop/presetIndex";


// default values
const QColor Canvas::defaultAmbientColor = QColor::fromRgbF(0.22,0.8,1.0);
const QColor Canvas::defaultDirectiveColor = QColor(255,255,255);
const double Canvas::defaultAmbientFactor = 0.67;
const double Canvas::defaultDirectiveFactor = 0.5;
const int Canvas::defaultCurrentLightDirection = 1;
const bool Canvas::defaultUseWire = false;
const double Canvas::defaultWireWidth = 1.0;
const QColor Canvas::defaultWireColor = QColor(255,128,0);
const QString Canvas::defaultDefaultView = QString("default 1");
const double Canvas::defaultAbFactor = 4.0;
const int Canvas::defaultMsaa = 2;

Canvas::Canvas(QSurfaceFormat format, QWidget *parent)
    : QOpenGLWidget(parent), mesh(nullptr),
      scale(1), zoom(1),
      anim(this, "perspective"), status(" "),
      meshInfo("")
{
    //delay this later for msaa
    //setFormat(format);
    QFile styleFile(":/qt/style.qss");
    styleFile.open( QFile::ReadOnly );
    setStyleSheet(styleFile.readAll());
    currentTransform = QMatrix4x4();

    QSettings settings;
    defaultView = settings.value(DEFAULT_VIEW,defaultDefaultView).value<QString>();
    abFactor = settings.value(AB_FACTOR,defaultAbFactor).value<float>();
    ambientColor = settings.value(AMBIENT_COLOR,defaultAmbientColor).value<QColor>();
    directiveColor = settings.value(DIRECTIVE_COLOR,defaultDirectiveColor).value<QColor>();
    ambientFactor = settings.value(AMBIENT_FACTOR,defaultAmbientFactor).value<float>();
    directiveFactor = settings.value(DIRECTIVE_FACTOR,defaultDirectiveFactor).value<float>();
    useWire = settings.value(USE_WIRE,defaultUseWire).value<bool>();
    wireWidth = settings.value(WIRE_WIDTH,defaultWireWidth).value<float>();
    wireColor = settings.value(WIRE_COLOR,defaultWireColor).value<QColor>();
    msaa = settings.value(MSAA,defaultMsaa).value<int>();

    format.setSamples(msaa);
    //qDebug() << "actual format" << format.renderableType();
    //qDebug() << format.samples();
    setFormat(format);


    // predefines rotations : name of the rotation, followed by a list of rotations
    // 4 values by rotation, angle then the rotating vector
    predefinedRotations["default 1"] = {      -90.0,      1.0,                  0.0, 0.0,   // original default
                                         180.0+15.0,      0.0,                  0.0, 1.0,
                                               15.0,      1.0, (float)-sin(M_PI/12), 0.0};

    predefinedRotations["default 2"] = { -90.0, 1.0, 0.0, 0.0,
                                        225.0, 0.0, 0.0, 1.0,
                                         35.0, 1.0, -1.0, 0.0};

    predefinedRotations["default 3"] = { -90.0, 1.0, 0.0, 0.0,
                                        45.0, 0.0, 0.0, 1.0,
                                        -35.0, 1.0, -1.0, 0.0};

    predefinedRotations["top"] =    { 180.0, 0.0, 1.0, 0.0};  //  X  Y

    predefinedRotations["bottom"] = { 180.0, 0.0, 1.0, 0.0,
                                      180.0, 1.0, 0.0, 0.0};  //  X -Y

    predefinedRotations["front"] =  { 180.0, 0.0, 1.0, 0.0,
                                      -90.0, 1.0, 0.0, 0.0};  //  X  Z

    predefinedRotations["rear"] =   { -90.0, 1.0, 0.0, 0.0};  // -X  Z

    predefinedRotations["left"] =   { -90.0, 0.0, 0.0, 1.0,
                                      -90.0, 0.0, 1.0, 0.0};  // -Y  Z

    predefinedRotations["right"] =  {  90.0, 0.0, 0.0, 1.0,   //  Y  Z
                                       90.0, 0.0, 1.0, 0.0};


    // qDebug() << "Nom : " + predefinedRotations.at(0).first;
    // qDebug() << "Values : " << predefinedRotations.at(0).second;

    // Fill direction list
    // Fill in directions
    nameDir.clear();
    listDir.clear();
    QList<QString> xname, yname, zname;
    xname << "right " << " " << "left ";
    yname << "top " << " " << "bottom ";
    zname << "rear " << " " << "front ";
    for (int i=-1; i<2 ; i++) {
        for (int j=-1; j<2; j++) {
            for (int k=-1; k<2; k++) {
                QString current = xname.at(i+1) + yname.at(j+1) + zname.at(k+1);
                if (!(i==0 && j==0 && k==0)) {
                    nameDir << current.simplified();
                    listDir << QVector3D((double)i,(double)j,(double)k);
                }
            }
        }
    }
    currentLightDirection = settings.value(CURRENT_LIGHT_DIRECTION,defaultCurrentLightDirection).value<int>();
    if (currentLightDirection < 0 || currentLightDirection >= nameDir.length()) {
        currentLightDirection = defaultCurrentLightDirection;
    }

    resetTransform();
    anim.setDuration(100);

    logo = new Logo(this);
    connect(logo, &Logo::logoChanged,this,[this]{update();});
    watermark = new Watermark(this);
    connect(watermark,&Watermark::watermarkChanged,this,[this]{update();});
    drawWatermark = false;
    drawLogo = false;
}

Canvas::~Canvas()
{
    makeCurrent();
    section.destroyGL();
    delete mesh;
    delete mesh_vertshader;
    delete backdrop;
    delete axis;
    doneCurrent();
}


void Canvas::view_anim(float v)
{
    anim.setStartValue(perspective);
    anim.setEndValue(v);
    anim.start();
}

void Canvas::view_perspective(float p, bool animate){
    if(animate)
    {
        view_anim(p);
    }
    else
    {
        set_perspective(p);
    }
}

void Canvas::draw_axes(bool d)
{
    drawAxes = d;
    update();
}

void Canvas::draw_infos(bool d)
{
    drawInfos = d;
    update();
}

void Canvas::draw_logo(bool d) {
    drawLogo = d;
    emit(drawLogoChanged(d));
    update();
}

void Canvas::draw_watermark(bool d) {
    drawWatermark = d;
    emit(drawWatermarkChanged(d));
    update();
}

void Canvas::invert_zoom(bool d)
{
    invertZoom = d;
    update();
}

void Canvas::setResetTransformOnLoad(bool d) {
    resetTransformOnLoad = d;
}

void Canvas::resetTransform() {
    // currentTransform.setToIdentity();
    // // apply some rotations to define initial orientation
    // currentTransform.rotate(-90.0, QVector3D(1, 0, 0));
    // currentTransform.rotate(180.0 + 15.0, QVector3D(0, 0, 1));
    // currentTransform.rotate(15.0, QVector3D(1, -sin(M_PI/12), 0));
    applyRotation(defaultView);
    //currentTransform.setToIdentity();
    zoom = 1;
}

void Canvas::load_mesh(Mesh* m, bool is_reload)
{
    delete mesh;
    mesh = new GLMesh(m);
    // Points may no longer be on the model, even after a reload
    measure.clear();
    QVector3D lower(m->xmin(), m->ymin(), m->zmin());
    QVector3D upper(m->xmax(), m->ymax(), m->zmax());
    if (!is_reload)
    {
        // centerOrg and scaleOrg are used to reset the view
        center = (lower + upper) / 2;
        centerOrg = center;
        scale = 2 / (upper - lower).length();
        scaleOrg = scale;

        // Reset other camera parameters
        zoom = 1;
        if (resetTransformOnLoad) {
            resetTransform();
        }
    }
    meshInfo = QStringLiteral("Triangles: %1\nX: [%2, %3]\nY: [%4, %5]\nZ: [%6, %7]").arg(m->triCount());
    for(int dIdx = 0; dIdx < 3; dIdx++) {
        meshInfo = meshInfo.arg(lower[dIdx]).arg(upper[dIdx]);
    }
    deltaX = upper[0]-lower[0];
    deltaY = upper[1]-lower[1];
    deltaZ = upper[2]-lower[2];
    axis->setScale(lower, upper);
    section.setBounds(lower, upper);
    // Planes stay over a reload, to compare both versions
    if (!is_reload)
    {
        section.removeAll();
    }
    emit sectionChanged();
    update();

    meshData.reset(m);
}

void Canvas::set_status(const QString &s)
{
    status = s;
    update();
}

void Canvas::set_perspective(float p)
{
    perspective = p;
    update();
}

void Canvas::set_drawMode(enum DrawMode mode)
{
    drawMode = mode;
    emit(drawModeChanged(mode));
    update();
}

DrawMode Canvas::get_drawMode() {
    return drawMode;
}

void Canvas::clear_status()
{
    status = "";
    update();
}

void Canvas::initializeGL()
{
    initializeOpenGLFunctions();
    // auto* logger = new QOpenGLDebugLogger(this);
    // if (logger->initialize()) {
    //     connect(logger, &QOpenGLDebugLogger::messageLogged, this,
    //             [](const QOpenGLDebugMessage& msg) {
    //                 qWarning() << msg.message();
    //             });
    //     logger->startLogging(QOpenGLDebugLogger::SynchronousLogging);
    // } else {
    //     qWarning() << "QOpenGLDebugLogger n'a pas pu s'initialiser (extension GL_KHR_debug absente ?)";
    // }
    //qDebug() << "Rendering :" << this->context()->format().renderableType();
    //qDebug() << "isOpenGLES() =" << this->context()->isOpenGLES();
    qDebug() << "GL_VERSION   =" << (const char*)this->context()->functions()->glGetString(GL_VERSION);
    qDebug() << "GL_VENDOR    =" << (const char*)this->context()->functions()->glGetString(GL_VENDOR);
    qDebug() << "GL_RENDERER  =" << (const char*)this->context()->functions()->glGetString(GL_RENDERER);

    mesh_vertshader = new QOpenGLShader(QOpenGLShader::Vertex);
    //mesh_vertshader->compileSourceFile(":/gl/mesh.vert");
    mesh_vertshader->compileSourceCode(addShaderHeader(QOpenGLShader::Vertex,":/gl/mesh.vert"));
    mesh_shader.addShader(mesh_vertshader);
    //mesh_shader.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/gl/mesh.frag");
    addHeaderlessShaderFromFile(mesh_shader,QOpenGLShader::Fragment, ":/gl/mesh.frag");
    mesh_shader.link();
    mesh_wireframe_shader.addShader(mesh_vertshader);
    //mesh_wireframe_shader.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/gl/mesh_wireframe.frag");
    addHeaderlessShaderFromFile(mesh_wireframe_shader,QOpenGLShader::Fragment, ":/gl/mesh_wireframe.frag");
    mesh_wireframe_shader.link();
    mesh_surfaceangle_shader.addShader(mesh_vertshader);
    //mesh_surfaceangle_shader.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/gl/mesh_surfaceangle.frag");
    addHeaderlessShaderFromFile(mesh_surfaceangle_shader,QOpenGLShader::Fragment, ":/gl/mesh_surfaceangle.frag");
    mesh_surfaceangle_shader.link();
    mesh_meshlight_shader.addShader(mesh_vertshader);
    //mesh_meshlight_shader.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/gl/mesh_light.frag");
    addHeaderlessShaderFromFile(mesh_meshlight_shader,QOpenGLShader::Fragment, ":/gl/mesh_light.frag");
    mesh_meshlight_shader.link();

    backdrop = new Backdrop();
    loadBackdropFromSettings();
    backdrop->setColors(backdropTL, backdropTR, backdropBL, backdropBR);

    axis = new Axis();

    section.initGL(mesh_vertshader);

    // watermark initialisation
    // watermarkText = QString("Watermark");
    // watermarkUseText = true;
    // watermark = renderWatermarkText();

    // logo initialisation
    //logo.load(":/qt/icons/fstl-e_64x64.png"); // Default logo
    //logo = zelogo->getImage();
    watermark->setNeedRender(true);
}


void Canvas::paintGL()
{
    // Debugging purpose
    // #ifndef QT_OPENGL_ES_2
    //     if (!context()->isOpenGLES())
    //         qDebug() << "GL_MULTISAMPLE before:" << (glIsEnabled(GL_MULTISAMPLE) ? "ON" : "off");
    // #endif
    // GLint samples = 0;
    // glGetIntegerv(GL_SAMPLES, &samples);   // current framebuffer samples
    // qDebug() << "GL_SAMPLES (FBO du widget):" << samples;

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0, 0.0, 0.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    backdrop->draw();
    glClear(GL_DEPTH_BUFFER_BIT);


    if (mesh)  draw_mesh();
    if (mesh && sectionMode) section.draw(*mesh, transform_matrix(), view_matrix());
    if (drawAxes) axis->draw(transform_matrix(), view_matrix(),
        orient_matrix(), aspect_matrix(), width() / float(height()));

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (measureMode)
    {
        measure.draw(painter, view_matrix() * transform_matrix(), size());
    }
    if (sectionMode)
    {
        static const char* names[] = {"X", "Y", "Z"};
        const int i = section.activeAxis();
        const QString text = i < 0 ? QString("Section view: add a plane with X, Y or Z")
            : QString("Section %1 = %2 (hidden: %3%1)")
                  .arg(names[i])
                  .arg(section.position(i), 0, 'f', 2)
                  .arg(section.hidesPositive(i) ? "+" : "-");
        painter.save();
        painter.setPen(Qt::white);
        painter.drawText(QRect(0, 8, width(), height()), Qt::AlignHCenter | Qt::AlignTop, text);
        painter.restore();
    }
    float textHeight = painter.fontInfo().pointSize();
    if (drawInfos) painter.drawText(QRect(10, textHeight, width(), height()), meshInfo);
    painter.drawText(10, height() - textHeight, status);

    if (drawInfos) {
        QString sWidth = QString("GL Width = %1").arg(width());
        QString sHeight = QString("GL Height = %1").arg(height());
        int sWidthLength = painter.fontMetrics().horizontalAdvance(sWidth);
        int sHeightLength = painter.fontMetrics().horizontalAdvance(sHeight);
        int origin = std::max(sWidthLength,sHeightLength);
        painter.drawText(width() - origin - 10, textHeight + 10, sWidth);
        painter.drawText(width() - origin - 10, 2.5* textHeight + 10, sHeight);

        QString deltaXString = QString("Delta X = %1 mm").arg(deltaX, 0, 'f', 2);
        QString deltaYString = QString("Delta Y = %1 mm").arg(deltaY, 0, 'f', 2);
        QString deltaZString = QString("Delta Z = %1 mm").arg(deltaZ, 0, 'f', 2);
        int deltaXStringLength = painter.fontMetrics().horizontalAdvance(deltaXString);
        int deltaYStringLength = painter.fontMetrics().horizontalAdvance(deltaYString);
        int deltaZStringLength = painter.fontMetrics().horizontalAdvance(deltaZString);
        origin = std::max(deltaXStringLength,std::max(deltaYStringLength,deltaZStringLength));
        painter.setPen(QColor(76,76,255));
        painter.drawText(width() - origin - 10, height() - 2 * textHeight + 10, deltaZString);
        painter.setPen(QColor(76,255,76));
        painter.drawText(width() - origin - 10, height() - 4 * textHeight + 10, deltaYString);
        painter.setPen(QColor(255,76,76));
        painter.drawText(width() - origin - 10, height() - 6 * textHeight + 10, deltaXString);
        int z=1;
    }

    // Watermark
    if (drawWatermark) {
        QPainter painterW(this);
        painterW.setRenderHint(QPainter::Antialiasing);
        painterW.setRenderHint(QPainter::SmoothPixmapTransform);
        painterW.setOpacity(watermark->getOpacity());                       // transparence

        QSize target = watermark->getImage().size().scaled(size(), Qt::KeepAspectRatio);
        QRect r(QPoint(0, 0), target);
        r.moveCenter(rect().center());
        painter.drawImage(r, watermark->getImage());
    }

    // Logo
    if (drawLogo) {
        QPainter painterL(this);
        painterL.setRenderHint(QPainter::Antialiasing);
        painterL.setOpacity(1.0);
        const int margin = 10;
        QImage curLogo = logo->getImage();
        const QSizeF s = curLogo.size() / curLogo.devicePixelRatio();
        LogoPosition logopos = logo->getPosition();
        QPointF pos;
        switch (logopos) {
        case topLeft:
            pos = QPointF(margin, margin);
            break;
        case topRight:
            pos = QPointF(width() - s.width() - margin, margin);
            break;
        case bottomLeft:
            pos = QPointF(margin, height() - s.height() - margin);
            break;
        case bottomRight:
            pos =QPointF(width() - s.width() - margin, height() - s.height() - margin);
            break;
        default: // should not be here
            pos = QPointF(margin, margin);
            break;
        }
        painterL.drawImage(pos, curLogo);
    }

}

void Canvas::draw_mesh()
{
    QOpenGLShaderProgram* selected_mesh_shader = NULL;
    if(drawMode == wireframe)
    {
        selected_mesh_shader = &mesh_wireframe_shader;
        //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    else
    {
        if(drawMode == shaded)
        {
            selected_mesh_shader = &mesh_shader;
        }
        else if (drawMode == surfaceangle)
        {
            selected_mesh_shader = &mesh_surfaceangle_shader;
        }
        else if (drawMode == meshlight)
        {
            selected_mesh_shader = &mesh_meshlight_shader;
        }
        //glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    selected_mesh_shader->bind();
    section.setUniforms(*selected_mesh_shader);

    // Load the transform and view matrices into the shader
    glUniformMatrix4fv(
                selected_mesh_shader->uniformLocation("transform_matrix"),
                1, GL_FALSE, transform_matrix().data());
    glUniformMatrix4fv(
                selected_mesh_shader->uniformLocation("view_matrix"),
                1, GL_FALSE, view_matrix().data());

    // Compensate for z-flattening when zooming
    glUniform1f(selected_mesh_shader->uniformLocation("zoom"), 1/zoom);

    if (drawMode == wireframe) {
        glUniform1f(selected_mesh_shader->uniformLocation("wireWidth"),0.5f);
        // TODO pref
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    // specific meshlight arguments
    if (drawMode == meshlight) {
        // Ambient Light Color, followed by the ambient light coefficient to use
        //glUniform4f(selected_mesh_shader->uniformLocation("ambient_light_color"),0.22f, 0.8f, 1.0f, 0.67f);
        glUniform4f(selected_mesh_shader->uniformLocation("ambient_light_color"),ambientColor.redF(), ambientColor.greenF(), ambientColor.blueF(), ambientFactor);
        // Directive Light Color, followed by the directive light coefficient to use
        //glUniform4f(selected_mesh_shader->uniformLocation("directive_light_color"),1.0f,1.0f,1.0f,0.5f);
        glUniform4f(selected_mesh_shader->uniformLocation("directive_light_color"),directiveColor.redF(),directiveColor.greenF(),directiveColor.blueF(),directiveFactor);

        // Directive Light Direction
        // dir 1,0,0  Light from the left
        // dir -1,0,0 Light from the right
        // dir 0,1,0  Light from bottom
        // dir 0,-1,0 Light from top
        // dir 0,0,1  Light from viewer (front)
        // dir 0,0,-1 Light from behind
        //
        // -1,-1,0 Light from top right
        //glUniform3f(selected_mesh_shader->uniformLocation("directive_light_direction"),-1.0f,-1.0f,0.0f);
        glUniform3f(selected_mesh_shader->uniformLocation("directive_light_direction"),listDir.at(currentLightDirection).x(), listDir.at(currentLightDirection).y(), listDir.at(currentLightDirection).z());
        glUniform1i(selected_mesh_shader->uniformLocation("useWire"),useWire);
        glUniform1f(selected_mesh_shader->uniformLocation("wireWidth"),wireWidth * 0.5f);
        // add empirical factor 0.3f to wireWidth as lines appears thicker with new fwidth method
        glUniform2f(selected_mesh_shader->uniformLocation("portSize"),(float)this->width(),(float)this->height());
        glUniform3f(selected_mesh_shader->uniformLocation("wireColor"),wireColor.redF(),wireColor.greenF(),wireColor.blueF());
    }

    // Find and enable the attribute location for vertex position
    const GLuint vp = selected_mesh_shader->attributeLocation("vertex_position");
    const GLuint bp = selected_mesh_shader->attributeLocation("bary_position");
    glEnableVertexAttribArray(vp);
    glEnableVertexAttribArray(bp);

    // Then draw the mesh with that vertex position
    mesh->draw(vp, bp);

    if (drawMode == wireframe) glDisable(GL_BLEND);

    // Reset draw mode for the background and anything else that needs to be drawn
   //glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Clean up state machine
    glDisableVertexAttribArray(vp);
    glDisableVertexAttribArray(bp);
    selected_mesh_shader->release();
}
QMatrix4x4 Canvas::orient_matrix() const
{
    QMatrix4x4 m = currentTransform;
    return m;
}
QMatrix4x4 Canvas::transform_matrix() const
{
    QMatrix4x4 m = orient_matrix();
    m.scale(scale);
    m.translate(-center);
    return m;
}
QMatrix4x4 Canvas::aspect_matrix() const
{
    QMatrix4x4 m;
    if (width() > height())
    {
        m.scale(-height() / float(width()), 1, 0.5);
    }
    else
    {
        m.scale(-1, width() / float(height()), 0.5);
    }
    return m;
}
QMatrix4x4 Canvas::view_matrix() const
{
    QMatrix4x4 m = aspect_matrix();
    m.scale(zoom, zoom, 1);
    m(3, 2) = perspective;
    return m;
}

void Canvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton ||
        event->button() == Qt::RightButton)
    {
        mouse_pos = event->pos();
        press_pos = event->pos();
        // Only a lone left button can place a point
        clickCandidate = measureMode && event->buttons() == Qt::LeftButton;
        if (sectionMode && event->buttons() == Qt::LeftButton)
        {
            dragAxis = section.grab(view_matrix() * transform_matrix(), size(), event->pos());
            if (dragAxis >= 0)
            {
                section.setActive(dragAxis);
                emit sectionChanged();
                update();
            }
        }
        if (!clickCandidate)
        {
            setCursor(dragAxis >= 0 ? Qt::SizeAllCursor : Qt::ClosedHandCursor);
        }
    }
}

void Canvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton ||
        event->button() == Qt::RightButton)
    {
        if (clickCandidate && event->button() == Qt::LeftButton)
        {
            add_measurePoint(press_pos);
        }
        clickCandidate = false;
        dragAxis = -1;
        if (measureMode)
        {
            setCursor(Qt::CrossCursor);
        }
        else
        {
            unsetCursor();
        }
    }
}

void Canvas::set_measureMode(bool b)
{
    measureMode = b;
    clickCandidate = false;
    if (b)
    {
        setCursor(Qt::CrossCursor);
    }
    else
    {
        measure.clear();
        unsetCursor();
    }
    update();
}

void Canvas::set_sectionMode(bool b)
{
    sectionMode = b;
    dragAxis = -1;
    if (!b)
    {
        section.removeAll();
    }
    emit sectionChanged();
    update();
}

void Canvas::set_sectionPlane(int axis, bool b)
{
    if (b)
    {
        const QMatrix4x4 inverted = (view_matrix() * transform_matrix()).inverted();
        const QVector3D viewDir = inverted.map(QVector3D(0, 0, 1)) - inverted.map(QVector3D(0, 0, -1));
        section.add(axis, viewDir);
    }
    else
    {
        section.remove(axis);
    }
    emit sectionChanged();
    update();
}

void Canvas::flip_section()
{
    section.flip();
    update();
}

void Canvas::set_sectionGhost(bool b)
{
    section.setGhost(b);
    update();
}

void Canvas::add_measurePoint(const QPoint& pos)
{
    const float snapRadius = 10;
    QVector3D p;
    if (meshData && pickPoint(*meshData, view_matrix() * transform_matrix(), size(), pos, snapRadius, p,
                              sectionMode ? &section : nullptr))
    {
        measure.addPoint(p);
        update();
    }
}


// This method change the referential of the mouse point coordinates
// into a referential x=[-1.0,1.0], y=[-1.0,1.0], with 0,0 being the
// center of the widget.
QPointF Canvas::changeMouseCoordinates(QPoint p) {
    QPointF pr;
    // Change coordinates
    double ws2 = this->width() / 2.0;
    double hs2 = this->height() / 2.0;
    pr.setX(p.x() / ws2 - 1.0);
    pr.setY(p.y() / hs2 - 1.0);
    return pr;
}

void Canvas::calcArcballTransform(QPointF p1, QPointF p2) {
    // Calc z1 & z2
    double x1 = p1.x();
    double x2 = p2.x();
    double y1 = p1.y();
    double y2 = p2.y();
    double p1sq = x1 * x1 + y1 * y1;
    double z1;
    if (p1sq <= 1) {
        z1 = sqrt(1.0 - p1sq);
    } else {
        x1 = x1 / sqrt(p1sq);
        y1 = y1 / sqrt(p1sq);
        z1 = 0.0;
    }
    double p2sq = x2 * x2 + y2 * y2;
    double z2;
    if (p2sq <= 1) {
        z2 = sqrt(1.0 - p2sq);
    } else {
        x2 = x2 / sqrt(p2sq);
        y2 = y2 / sqrt(p2sq);
        z2 = 0.0;
    }

    // set v1 and v2
    QVector3D v1(x1, y1, z1);
    QVector3D v2(x2, y2, z2);

    // calc v1 cross v2
    QVector3D v1xv2 = QVector3D::crossProduct(v1, v2);
    QVector3D v1xv2Obj = currentTransform.inverted().mapVector(v1xv2);

    // calc angle
    double angle = acos(std::min(1.0f,QVector3D::dotProduct(v1, v2))) * 180.0 / M_PI;
    
    // apply transform
    currentTransform.rotate(abFactor*angle,v1xv2Obj);
}

void Canvas::mouseMoveEvent(QMouseEvent* event)
{
    auto p = event->pos();
    auto d = p - mouse_pos;

    if (clickCandidate)
    {
        // Keep the view still until it is clear that this is a drag
        if ((p - press_pos).manhattanLength() < QApplication::startDragDistance())
        {
            return;
        }
        clickCandidate = false;
        setCursor(dragAxis >= 0 ? Qt::SizeAllCursor : Qt::ClosedHandCursor);
    }

    if (event->buttons() & Qt::LeftButton && dragAxis >= 0)
    {
        section.drag(dragAxis, view_matrix() * transform_matrix(), size(), mouse_pos, p);
        update();
    }
    else if (event->buttons() & Qt::LeftButton)
    {
        QPointF p1r = changeMouseCoordinates(mouse_pos);
        QPointF p2r = changeMouseCoordinates(p);
        calcArcballTransform(p1r,p2r);

        update();
    }
    else if (event->buttons() & Qt::RightButton)
    {
        center = transform_matrix().inverted().map(
                 view_matrix().inverted().map(
                 QVector3D(-d.x() / (0.5*width()),
                            d.y() / (0.5*height()), 0)));
        update();
    }
    mouse_pos = p;
}

void Canvas::wheelEvent(QWheelEvent *event)
{
    // Find GL position before the zoom operation
    // (to zoom about mouse cursor)
// event->pos() obsolete since introduction of event->position() in 5.14
// but we still want to be able compile with 5.12 which is the minimum requirement in CmakeLists.txt
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
    auto p = event->pos();
#else
    auto p = event->position();
#endif
    QVector3D v(1 - p.x() / (0.5*width()),
                p.y() / (0.5*height()) - 1, 0);
    QVector3D a = transform_matrix().inverted().map(
                  view_matrix().inverted().map(v));

    if (event->angleDelta().y() < 0)
    {
        for (int i=0; i > event->angleDelta().y(); --i)
            if (invertZoom)
                zoom /= 1.001;
            else 
                zoom *= 1.001;
    }
    else if (event->angleDelta().y() > 0)
    {
        for (int i=0; i < event->angleDelta().y(); ++i)
            if (invertZoom) 
                zoom *= 1.001;
            else 
                zoom /= 1.001;
    }

    // Then find the cursor's GL position post-zoom and adjust center.
    QVector3D b = transform_matrix().inverted().map(
                  view_matrix().inverted().map(v));
    center += b - a;
    update();
}

void Canvas::resizeGL(int width, int height)
{
    glViewport(0, 0, width, height);
    if (watermark->getUseText()) {
        watermark->setNeedRender(true);
    }
}

QColor Canvas::getAmbientColor() {
    return ambientColor;
}

void Canvas::setAmbientColor(QColor c) {
    ambientColor = c;
    QSettings settings;
    settings.setValue(AMBIENT_COLOR,c);
}

double Canvas::getAmbientFactor() {
    return (float) ambientFactor;
}

void Canvas::setAmbientFactor(double f) {
    ambientFactor = (float) f;
    QSettings settings;
    settings.setValue(AMBIENT_FACTOR,f);
}

void Canvas::resetAmbientColor() {
    setAmbientColor(defaultAmbientColor);
    setAmbientFactor(defaultAmbientFactor);
}

QColor Canvas::getDirectiveColor() {
    return directiveColor;
}

void Canvas::setDirectiveColor(QColor c) {
    directiveColor = c;
    QSettings settings;
    settings.setValue(DIRECTIVE_COLOR,c);
}

double Canvas::getDirectiveFactor() {
    return (float) directiveFactor;
}

void Canvas::setDirectiveFactor(double f) {
    directiveFactor = (float) f;
    QSettings settings;
    settings.setValue(DIRECTIVE_FACTOR,f);
}

void Canvas::resetDirectiveColor() {
    setDirectiveColor(defaultDirectiveColor);
    setDirectiveFactor(defaultDirectiveFactor);
}

QList<QString> Canvas::getNameDir() {
    return nameDir;
}

QList<QVector3D> Canvas::getListDir() {
    return listDir;
}

int Canvas::getCurrentLightDirection() {
    return currentLightDirection;
}

void Canvas::setCurrentLightDirection(int ind) {
    currentLightDirection = ind;
    QSettings settings;
    settings.setValue(CURRENT_LIGHT_DIRECTION,currentLightDirection);
}

void Canvas::resetCurrentLightDirection() {
    setCurrentLightDirection(defaultCurrentLightDirection);
}

bool Canvas::getUseWire() {
    return useWire;
}

void Canvas::setUseWire(bool b) {
    useWire = b;
    QSettings settings;
    settings.setValue(USE_WIRE,useWire);
    emit(meshLightUseWireChanged(b));
}

void Canvas::resetUseWire() {
    setUseWire(defaultUseWire);
}

double Canvas::getWireWidth() {
    return (double) wireWidth;
}

void Canvas::setWireWidth(double w) {
    wireWidth = (float) w;
    QSettings settings;
    settings.setValue(WIRE_WIDTH,w);
}

void Canvas::resetWireWidth() {
    setWireWidth(defaultWireWidth);
}

QColor Canvas::getWireColor() {
    return wireColor;
}

void Canvas::setWireColor(QColor c) {
    wireColor = c;
    QSettings settings;
    settings.setValue(WIRE_COLOR,wireColor);
}

void Canvas::resetWireColor() {
    setWireColor(defaultWireColor);
}

void Canvas::resetView() {
    zoom = 1;
    recenterView();
    resetTransform();
}

void Canvas::applyRotation(QString name) {
    QString rot = name.toLower();
    // if name is not valid we use "default 1"
    if (!predefinedRotations.keys().contains(rot)) {
        rot = defaultDefaultView;
    }
    currentTransform.setToIdentity();
    QList<float> q = predefinedRotations.value(rot);
    QList<float> q2 = predefinedRotations.value("default 1");
    int nrot = q.size() / 4;
    for (int i = 0; i < nrot; i++) {
        currentTransform.rotate(q.at(i*4),q.at(i*4+1),q.at(i*4+2),q.at(i*4+3));
    }
}

QString Canvas::getDefaultView() {
    return defaultView;
}

void Canvas::setDefaultView(QString v) {
    if (predefinedRotations.keys().contains(v.toLower())) {
        defaultView = v;
        QSettings settings;
        settings.setValue(DEFAULT_VIEW,v);
    }
}

void Canvas::recenterView() {
    center = centerOrg;
    scale = scaleOrg;
}

double Canvas::getAbFactor() {
    return (double) abFactor;
}

void Canvas::setAbFactor(double f) {
    abFactor = (float) f;
    QSettings settings;
    settings.setValue(AB_FACTOR,f);
}

void Canvas::resetAbFactor() {
    setAbFactor(defaultAbFactor);
}

int Canvas::getMsaa() {
    return msaa;
}

void Canvas::setMsaa(int m) {
    msaa = m;
    QSettings settings;
    settings.setValue(MSAA,msaa);
}

void Canvas::resetMsaa() {
    setMsaa(defaultMsaa);
}

void Canvas::setBackdropCorners(const QColor& tl, const QColor& tr,
                                const QColor& bl, const QColor& br) {
    backdropTL = tl; backdropTR = tr; backdropBL = bl; backdropBR = br;
    QSettings settings;
    settings.setValue(BACKDROP_TOP_LEFT, tl);
    settings.setValue(BACKDROP_TOP_RIGHT, tr);
    settings.setValue(BACKDROP_BOTTOM_LEFT, bl);
    settings.setValue(BACKDROP_BOTTOM_RIGHT, br);
    backdrop->setColors(tl, tr, bl, br);
    update();
}

void Canvas::setBackdropTLCorner(const QColor& color) {
    backdropTL = color;
    QSettings settings;
    settings.setValue(BACKDROP_TOP_LEFT, color);
    backdrop->setTopLeft(color);
    update();
}

void Canvas::setBackdropTRCorner(const QColor& color) {
    backdropTR = color;
    QSettings settings;
    settings.setValue(BACKDROP_TOP_RIGHT, color);
    backdrop->setTopRight(color);
    update();
}

void Canvas::setBackdropBLCorner(const QColor& color) {
    backdropBL = color;
    QSettings settings;
    settings.setValue(BACKDROP_BOTTOM_LEFT, color);
    backdrop->setBottomLeft(color);
    update();
}

void Canvas::setBackdropBRCorner(const QColor& color) {
    backdropBR = color;
    QSettings settings;
    settings.setValue(BACKDROP_BOTTOM_RIGHT, color);
    backdrop->setBottomRight(color);
    update();
}

void Canvas::loadBackdropFromSettings() {
    const QSettings settings;
    backdropTL = settings.value(BACKDROP_TOP_LEFT, tlStandardBackdrop).value<QColor>();
    backdropTR = settings.value(BACKDROP_TOP_RIGHT, trStandardBackdrop).value<QColor>();
    backdropBL = settings.value(BACKDROP_BOTTOM_LEFT, blStandardBackdrop).value<QColor>();
    backdropBR = settings.value(BACKDROP_BOTTOM_RIGHT, brStandardBackdrop).value<QColor>();
}

void Canvas::setBackdropPresetIndex(const int index) {
    QSettings settings;
    settings.setValue(BACKDROP_PRESET_INDEX, index);
}

int Canvas::getBackdropPresetIndex() {
    const QSettings settings;
    return settings.value(BACKDROP_PRESET_INDEX, 1).toInt();
}
