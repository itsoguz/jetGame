#include "GameWidget.hpp"
#include <QKeyEvent>
#include <QDebug>
#include <QOpenGLShaderProgram>
#include <cstdlib>
#include <ctime>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int PLAYER_WIDTH = 100;
const int PLAYER_HEIGHT = 50;
const int PLANE_WIDTH = 100;
const int PLANE_HEIGHT = 50;
const int BULLET_WIDTH = 20;
const int BULLET_HEIGHT = 10;
const int BULLET_SPEED = 5;
const int PLAYER_SPEED = 10;

GameWidget::GameWidget(QWidget *parent)
    : QOpenGLWidget(parent), gameOver(false),
    planeTexture(nullptr), explosionTexture(nullptr), jetTexture(nullptr)
{
    srand(static_cast<unsigned>(time(nullptr)));
    setFixedSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    player = { 0, (WINDOW_HEIGHT - PLAYER_HEIGHT) / 2, PLAYER_WIDTH, PLAYER_HEIGHT };

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        gameLoop();
        update();
    });
    timer->start(16); // ~60 FPS
}

GameWidget::~GameWidget() {
    makeCurrent();
    delete planeTexture;
    delete explosionTexture;
    delete jetTexture;
    doneCurrent();
}

void GameWidget::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.0f, 0.2f, 0.2f, 1.0f);

    // Load images and convert to both QPixmaps and OpenGL textures
    QImage planeImg("textures/plane.png");
    if (!planeImg.isNull()) {
        planePixmap = QPixmap::fromImage(planeImg);
        planeTexture = new QOpenGLTexture(planeImg.flipped(Qt::Vertical));
        planeTexture->setMinificationFilter(QOpenGLTexture::Linear);
        planeTexture->setMagnificationFilter(QOpenGLTexture::Linear);
        qDebug() << "Plane texture loaded successfully, size:" << planeImg.size();
    } else {
        qDebug() << "Failed to load plane.png";
    }

    QImage explosionImg("textures/explosion.png");
    if (!explosionImg.isNull()) {
        explosionPixmap = QPixmap::fromImage(explosionImg);
        explosionTexture = new QOpenGLTexture(explosionImg.flipped(Qt::Vertical));
        explosionTexture->setMinificationFilter(QOpenGLTexture::Linear);
        explosionTexture->setMagnificationFilter(QOpenGLTexture::Linear);
        qDebug() << "Explosion texture loaded successfully, size:" << explosionImg.size();
    } else {
        qDebug() << "Failed to load explosion.png";
    }

    QImage jetImg("textures/jet.png");
    if (!jetImg.isNull()) {
        jetPixmap = QPixmap::fromImage(jetImg);
        jetTexture = new QOpenGLTexture(jetImg.flipped(Qt::Vertical));
        jetTexture->setMinificationFilter(QOpenGLTexture::Linear);
        jetTexture->setMagnificationFilter(QOpenGLTexture::Linear);
        qDebug() << "Jet texture loaded successfully, size:" << jetImg.size();
    } else {
        qDebug() << "Failed to load jet.png";
    }

    qDebug() << "OpenGL Version:" << (char*)glGetString(GL_VERSION);
    qDebug() << "OpenGL Renderer:" << (char*)glGetString(GL_RENDERER);
}

void GameWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);

    // Set up 2D orthographic projection using modern OpenGL
    QMatrix4x4 projection;
    projection.ortho(0, w, h, 0, -1, 1);

    // Store the projection matrix for use in paintGL
    projectionMatrix = projection;
}

void GameWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Use Qt's QPainter for simpler 2D rendering
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(0, 0, width(), height(), QColor(0, 51, 51)); // Dark teal background

    // Draw planes
    for (const auto &p : planes) {
        if (planeTexture) {
            drawTexture(&painter, planeTexture, p.x, p.y, PLANE_WIDTH, PLANE_HEIGHT);
        } else {
            // Fallback: draw colored rectangle
            painter.fillRect(p.x, p.y, PLANE_WIDTH, PLANE_HEIGHT, Qt::red);
        }
    }

    // Draw bullets
    painter.fillRect(0, 0, 0, 0, Qt::transparent); // Reset any previous fill
    for (const auto &b : bullets) {
        painter.fillRect(b.x, b.y, BULLET_WIDTH, BULLET_HEIGHT, Qt::yellow);
    }

    if (!gameOver) {
        // Draw player jet
        if (jetTexture) {
            drawTexture(&painter, jetTexture, player.x, player.y, PLAYER_WIDTH, PLAYER_HEIGHT);
        } else {
            // Fallback: draw colored rectangle
            painter.fillRect(player.x, player.y, PLAYER_WIDTH, PLAYER_HEIGHT, Qt::blue);
        }
    } else {
        // Draw explosion
        if (explosionTexture) {
            drawTexture(&painter, explosionTexture, explosionRect.x, explosionRect.y, explosionRect.w, explosionRect.h);
        } else {
            // Fallback: draw colored rectangle
            painter.fillRect(explosionRect.x, explosionRect.y, explosionRect.w, explosionRect.h, Qt::red);
        }

        // Draw game over overlay
        painter.fillRect(300, 250, 200, 50, QColor(255, 0, 0, 128)); // Semi-transparent red
        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 16));
        painter.drawText(320, 280, "GAME OVER");
        painter.drawText(310, 300, "Press R to restart");
    }

    // Show controls
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 10));
    painter.drawText(10, 20, "Use Arrow Keys or WASD to move");
    painter.drawText(10, 35, "Press R to restart");
}

void GameWidget::drawTexture(QPainter *painter, QOpenGLTexture *texture, int x, int y, int w, int h) {
    QPixmap *pixmap = nullptr;

    // Get the corresponding pixmap
    if (texture == planeTexture) {
        pixmap = &planePixmap;
    } else if (texture == jetTexture) {
        pixmap = &jetPixmap;
    } else if (texture == explosionTexture) {
        pixmap = &explosionPixmap;
    }

    if (pixmap && !pixmap->isNull()) {      // First check if pointer is not null, later call .isNull() on a valid pointer to avoid program crash
        // Draw the actual texture/pixmap
        painter->drawPixmap(x, y, w, h, *pixmap);
    } else {
        // Fallback to colored rectangles
        if (texture == planeTexture) {
            painter->fillRect(x, y, w, h, QColor(150, 0, 0)); // Dark red for enemy planes
            painter->setPen(Qt::white);
            painter->drawRect(x, y, w, h);
        } else if (texture == jetTexture) {
            painter->fillRect(x, y, w, h, QColor(0, 0, 150)); // Dark blue for player jet
            painter->setPen(Qt::white);
            painter->drawRect(x, y, w, h);
        } else if (texture == explosionTexture) {
            painter->fillRect(x, y, w, h, QColor(255, 100, 0)); // Orange for explosion
            painter->setPen(Qt::red);
            painter->drawRect(x, y, w, h);
        }
    }
}

void GameWidget::keyPressEvent(QKeyEvent *event) {
    if (!gameOver) {
        switch (event->key()) {
        case Qt::Key_Up:
        case Qt::Key_W:
            if (player.y > 0) {
                player.y -= PLAYER_SPEED;
            }
            break;
        case Qt::Key_Down:
        case Qt::Key_S:
            if (player.y + PLAYER_HEIGHT < WINDOW_HEIGHT) {
                player.y += PLAYER_SPEED;
            }
            break;
        case Qt::Key_R:
            // Reset game
            gameOver = false;
            planes.clear();
            bullets.clear();
            player.y = (WINDOW_HEIGHT - PLAYER_HEIGHT) / 2;
            break;
        }
    } else {
        // Allow reset when game is over
        if (event->key() == Qt::Key_R || event->key() == Qt::Key_Space) {
            gameOver = false;
            planes.clear();
            bullets.clear();
            player.y = (WINDOW_HEIGHT - PLAYER_HEIGHT) / 2;
        }
    }
}

void GameWidget::gameLoop() {
    if (!gameOver) {
        // Spawn planes and bullets
        if (planes.size() < 4 && rand() % 60 == 0) {    // Spawn a new plane once a second, 60 fps
            Plane newPlane = {WINDOW_WIDTH, rand() % (WINDOW_HEIGHT - PLANE_HEIGHT), rand() % 3 + 2};   // newPlane(x, y, speed)
            planes.push_back(newPlane);

            Bullet newBullet = {newPlane.x, newPlane.y + PLANE_HEIGHT / 2 - BULLET_HEIGHT / 2, BULLET_SPEED};
            bullets.push_back(newBullet);
        }

        // Update planes
        for (auto it = planes.begin(); it != planes.end();) {
            it->x -= it->speedX;        // move the plane, speedX pixels left
            if (it->x + PLANE_WIDTH < 0) {
                it = planes.erase(it);
            } else {
                ++it;
            }
        }

        // Update bullets and check collisions
        for (auto it = bullets.begin(); it != bullets.end();) {
            it->x -= it->speedX;

            Rect bulletRect = { it->x, it->y, BULLET_WIDTH, BULLET_HEIGHT };
            if (checkCollision(bulletRect, player)) {
                gameOver = true;
                explosionRect = player;
                break;
            }

            if (it->x + BULLET_WIDTH < 0) {
                it = bullets.erase(it);
            } else {
                ++it;
            }
        }
    }
}

bool GameWidget::checkCollision(const Rect &r1, const Rect &r2) {
    return !(r1.x + r1.w <= r2.x || r1.x >= r2.x + r2.w ||
             r1.y + r1.h <= r2.y || r1.y >= r2.y + r2.h);
}
