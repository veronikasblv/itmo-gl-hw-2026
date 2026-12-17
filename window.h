#pragma once

#include <QElapsedTimer>
#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QPoint>
#include <QSet>
#include <QVector3D>

#include "gltfloader/gltfloader.h"
#include "openglwidget.h"

class Window : public OpenGLWidget {
    Q_OBJECT

   public:
    Window();
    ~Window();

    void onInit() override;
    void onRender() override;
    void onResize(size_t width, size_t height) override;

   protected:
    bool event(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

   private:
    GLint viewPosUniform_ = -1;
    GLint directionalDirUniform_ = -1;
    GLint directionalIntensityUniform_ = -1;
    GLint spotDirUniform_ = -1;
    GLint spotIntensityUniform_ = -1;
    GLint spotAngleCosUniform_ = -1;

    GLint modelUniform_ = -1;
    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;
    GLint morphUniform_ = -1;

    int morphPercent_ = 0;
    int directionalIntensityPercent_ = 50;
    int directionalYaw_ = 0;
    int directionalPitch_ = 0;
    int spotIntensityPercent_ = 50;
    int spotHalfAngle_ = 10;
    int spotYaw_ = 0;
    int spotPitch_ = 0;

    QVector3D cameraPosition_{0.0f, 0.0f, 1.5f};
    float cameraYaw_ = 0.0f;
    float cameraPitch_ = 0.0f;
    QPoint lastMousePosition_;
    QSet<int> movementKeys_;
    QElapsedTimer timer_;

    QMatrix4x4 model_;
    QMatrix4x4 view_;
    QMatrix4x4 projection_;

    std::unique_ptr<GltfModel> jojoModel_;
    std::unique_ptr<GltfModel> venusModel_;

    QOpenGLBuffer vbo_{QOpenGLBuffer::Type::VertexBuffer};
    QOpenGLBuffer ibo_{QOpenGLBuffer::Type::IndexBuffer};
    QOpenGLVertexArrayObject vao_;

    std::unique_ptr<QOpenGLShaderProgram> program_;
};
