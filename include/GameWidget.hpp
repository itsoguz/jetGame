#ifndef GAMEWIDGET_HPP
#define GAMEWIDGET_HPP

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLTexture>
#include <QTimer>
#include <QPainter>
#include <QMatrix4x4>
#include <vector>

struct Plane {
    int x, y;
    int speedX;
};

struct Bullet {
    int x, y;
    int speedX;
};

class GameWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit GameWidget(QWidget *parent = nullptr);
    ~GameWidget();

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    struct Rect { int x, y, w, h; };

    Rect player;
    Rect explosionRect;
    std::vector<Plane> planes;
    std::vector<Bullet> bullets;
    bool gameOver;

    QOpenGLTexture *planeTexture;
    QOpenGLTexture *explosionTexture;
    QOpenGLTexture *jetTexture;

    // Pixmaps for QPainter rendering
    QPixmap planePixmap;
    QPixmap explosionPixmap;
    QPixmap jetPixmap;

    QMatrix4x4 projectionMatrix;

    void gameLoop();
    bool checkCollision(const Rect &r1, const Rect &r2);
    void drawTexture(QPainter *painter, QOpenGLTexture *texture, int x, int y, int w, int h);
};

#endif // GAMEWIDGET_HPP
