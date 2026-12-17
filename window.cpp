#include "window.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QSlider>
#include <QVBoxLayout>
#include <QtMath>
#include <algorithm>
#include <cmath>

const QVector3D worldUp(0.0f, 1.0f, 0.0f);

QVector3D directionFromAngles(float yaw, float pitch) {
    const float yawRadians = qDegreesToRadians(yaw);
    const float pitchRadians = qDegreesToRadians(pitch);
    const float horizontal = std::cos(pitchRadians);
    return {std::sin(yawRadians) * horizontal, std::sin(pitchRadians), -std::cos(yawRadians) * horizontal};
}

Window::Window() {
    QWidget* controlsPanel = new QWidget(this);
    controlsPanel->setStyleSheet("QLabel { font-size: 12px; color: white; }");
    auto* controlsLayout = new QVBoxLayout(controlsPanel);

    auto* fpsLabel = new QLabel("FPS: 0", controlsPanel);
    fpsLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    controlsLayout->addWidget(fpsLabel);
    connect(this, &Window::fpsUpdated, fpsLabel, [fpsLabel](double fps) {
        fpsLabel->setText(QString("FPS: %1").arg(fps, 0, 'f', 0));
    });

    const auto addSlider = [this, controlsPanel, controlsLayout](const QString& label, int min, int max, int& setting) {
        auto* row = new QHBoxLayout;
        auto* nameLabel = new QLabel(label, controlsPanel);
        auto* slider = new QSlider(Qt::Horizontal, controlsPanel);
        slider->setRange(min, max);
        slider->setValue(setting);
        slider->setFocusPolicy(Qt::NoFocus);
        slider->setFixedWidth(90);
        auto* valueLabel = new QLabel(QString::number(setting), controlsPanel);

        row->addWidget(nameLabel, 1);
        row->addWidget(slider);
        row->addWidget(valueLabel);
        controlsLayout->addLayout(row);
        connect(slider, &QSlider::valueChanged, this, [&setting, valueLabel](int value) {
            setting = value;
            valueLabel->setText(QString::number(value));
        });
    };
    addSlider("morph, %", 0, 100, morphPercent_);
    addSlider("directional: intensity, %", 0, 100, directionalIntensityPercent_);
    addSlider("directional: yaw, degrees", -90, 90, directionalYaw_);
    addSlider("directional: pitch, degrees", -90, 90, directionalPitch_);
    addSlider("spot: intensity, %", 0, 100, spotIntensityPercent_);
    addSlider("spot: half-angle, degrees", 0, 60, spotHalfAngle_);
    addSlider("spot: yaw, degrees", -90, 90, spotYaw_);
    addSlider("spot: pitch, degrees", -90, 90, spotPitch_);

    controlsPanel->adjustSize();
    controlsPanel->raise();
}

Window::~Window() {
    program_.reset();
}

void Window::onInit() {
    // Configure shaders
    program_ = std::make_unique<QOpenGLShaderProgram>(this);
    program_->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/template.vs");
    program_->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/template.fs");
    if ( !program_->link() ) {
        qDebug() << "Ошибка линковки:" << program_->log();
    }
    program_->bind();
    program_->setUniformValue("spot_pos", QVector3D(0.0f, 0.0f, 1.0f));
    program_->release();

    const auto loadModel = [this](const char* path) -> std::unique_ptr<GltfModel> {
        auto model = std::make_unique<GltfModel>();
        GltfLoader loader = GltfLoader();
        int result = loader.loadModel(*model, path);
        if ( result != 0 ) {
            qDebug() << "Ошибка загрузки модели";
        }
        model->translateToCoordinates(0.0, 0.0, 0.0);
        model->fitToBoundingBox(1.0, 1.0, 1.0);
        model->onInit(*program_);
        return model;
    };
    venusModel_ = loadModel(":/models/venus.glb");
    jojoModel_ = loadModel(":/models/jojo.glb");

    // Configure uniforms
    modelUniform_ = program_->uniformLocation("model");
    viewUniform_ = program_->uniformLocation("view");
    projectionUniform_ = program_->uniformLocation("projection");
    morphUniform_ = program_->uniformLocation("morph");

    viewPosUniform_ = program_->uniformLocation("view_pos");
    directionalDirUniform_ = program_->uniformLocation("directional_dir");
    directionalIntensityUniform_ = program_->uniformLocation("directional_intensity");
    spotDirUniform_ = program_->uniformLocation("spot_dir");
    spotIntensityUniform_ = program_->uniformLocation("spot_intensity");
    spotAngleCosUniform_ = program_->uniformLocation("spot_angle_cos");

    // Start timer for animation (if needed)
    timer_.start();

    // Еnable depth test and face culling
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Clear all FBO buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Window::onRender() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float elapsed = std::min(timer_.restart() / 1000.0f, 0.05f);

    const QVector3D forward = directionFromAngles(cameraYaw_, cameraPitch_);
    const QVector3D right = QVector3D::crossProduct(forward, worldUp).normalized();
    const QVector3D movement = forward * (movementKeys_.contains(Qt::Key_W) - movementKeys_.contains(Qt::Key_S)) + right * (movementKeys_.contains(Qt::Key_D) - movementKeys_.contains(Qt::Key_A));
    cameraPosition_ += movement.normalized() * (1.5f * elapsed);

    view_.setToIdentity();
    view_.lookAt(cameraPosition_, cameraPosition_ + forward, worldUp);

    // Bind shader program
    program_->bind();

    // Update uniform values
    program_->setUniformValue(modelUniform_, model_);
    program_->setUniformValue(viewUniform_, view_);
    program_->setUniformValue(projectionUniform_, projection_);

    const float morph = (50 - std::abs(morphPercent_ - 50)) / 50.0f;
    const float spotHalfAngleRadians = qDegreesToRadians(static_cast<float>(spotHalfAngle_));
    program_->setUniformValue(morphUniform_, morph);
    program_->setUniformValue(viewPosUniform_, cameraPosition_);
    program_->setUniformValue(directionalDirUniform_, directionFromAngles(directionalYaw_, directionalPitch_));
    program_->setUniformValue(directionalIntensityUniform_, directionalIntensityPercent_ / 100.0f);
    program_->setUniformValue(spotDirUniform_, directionFromAngles(spotYaw_, spotPitch_));
    program_->setUniformValue(spotIntensityUniform_, spotIntensityPercent_ / 100.0f);
    program_->setUniformValue(spotAngleCosUniform_, std::cos(spotHalfAngleRadians));

    program_->release();

    auto& gltfmodel_ = morphPercent_ < 50 ? venusModel_ : jojoModel_;
    gltfmodel_->onRender(*program_);

    update();
}

bool Window::event(QEvent* event) {
    const auto type = event->type();
    if ( type == QEvent::WindowDeactivate )
        movementKeys_.clear();

    if ( type == QEvent::KeyPress || type == QEvent::KeyRelease ) {
        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        const int key = keyEvent->key();
        if ( key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ) {
            if ( !keyEvent->isAutoRepeat() ) {
                if ( type == QEvent::KeyPress )
                    movementKeys_.insert(key);
                else
                    movementKeys_.remove(key);
            }
            return true;
        }
    }
    return OpenGLWidget::event(event);
}

void Window::mousePressEvent(QMouseEvent* event) {
    if ( event->button() == Qt::LeftButton ) {
        lastMousePosition_ = event->pos();
        event->accept();
        return;
    }
    OpenGLWidget::mousePressEvent(event);
}

void Window::mouseMoveEvent(QMouseEvent* event) {
    if ( event->buttons().testFlag(Qt::LeftButton) ) {
        const QPoint delta = event->pos() - lastMousePosition_;
        lastMousePosition_ = event->pos();
        constexpr float sensitivity = 0.25f;
        cameraYaw_ += delta.x() * sensitivity;
        cameraPitch_ = std::clamp(cameraPitch_ - delta.y() * sensitivity, -89.0f, 89.0f);
        event->accept();
        return;
    }
    OpenGLWidget::mouseMoveEvent(event);
}

void Window::onResize(const size_t width, const size_t height) {
    // Configure viewport
    glViewport(0, 0, static_cast<GLint>(width), static_cast<GLint>(height));

    // Configure matrix
    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    const auto zNear = 0.1f;
    const auto zFar = 100.0f;
    const auto fov = 60.0f;
    projection_.setToIdentity();
    projection_.perspective(fov, aspect, zNear, zFar);
}
