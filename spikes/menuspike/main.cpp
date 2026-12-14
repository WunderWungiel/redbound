/*
 * Redbound for Symbian, Phase 2 (plan 2026-12-14-symbian-port-menu.md), Task 0:
 * device spike. Throwaway; deleted in Task 7.
 *
 * Questions:
 *   (1) Does hiding the QGLWidget, or covering it with another top-level window,
 *       lose the GL context or the textures?
 *   (2) How long does the QDeclarativeView take to show, the first and the second time?
 *   (3) Does GL_OUT_OF_MEMORY follow when the view has been up while ~24 MB of
 *       textures are loaded?
 *   (4) Do the Avkon foreground events come back in pairs when the view closes?
 *
 * What it does: a full-screen landscape QGLWidget uploads 24 RGBA textures of
 * 512x512 (24 MB), each one flat colour, and draws them as a 6x4 grid every
 * frame from its own loop (processEvents + draw + swap, as the game does). A tap
 * in the top right corner (the white square) opens a QDeclarativeView with
 * qrc:/Menu.qml in a nested QEventLoop (as PortMenuHost will). The view is made
 * on the first opening and kept. Openings alternate between two show modes:
 *   SeparateWindowGameHidden: game->hide(), then view->showFullScreen()
 *   SeparateWindowGameShown:  view->showFullScreen() over the game
 * On close: view->hide(), game->showFullScreen() + activateWindow(), then the
 * context is checked at once, and on the first frame drawn afterwards one pixel
 * of every cell is read back and compared with its texture's colour, and a 4 MB
 * texture (1024x1024 RGBA) is uploaded and deleted to see whether it gives
 * GL_OUT_OF_MEMORY.
 * Graphics system: openvg (the Symbian default), or raster with DEFINES += SPIKE_RASTER.
 * Log: F:/menuspike.log (raster: F:/menuspike-raster.log), else E:, else C:/Data.
 *
 * FINDINGS (one run of each build on a Nokia 808, Belle, Qt runtime 4.8; openvg: 11 openings,
 * raster: 10; no phone with 32 MB of graphics memory was tested):
 *   (1) Context and textures survive both show modes, in both graphics systems, every time:
 *       right after closing and after the first frame, isValid 1, eglGetCurrentContext 1,
 *       EGL error 0x3000, glGetError 0, glIsTexture 24 of 24. No swap error was logged. The
 *       readback found 23 of 24 cells right each time; the "wrong" cell 23 read 255,255,255
 *       because the white corner square is drawn over its centre (a flaw in the test, not a
 *       lost texture). While the view is up, Avkon reports the game window "not visible"
 *       (0x2) in both modes, and "visible" (0x5) again after the close.
 *   (2) First opening: the view is made and Menu.qml loaded in 1262 ms (openvg) / 1274 ms
 *       (raster), then the first paint comes 52 / 49 ms after show(). Later openings: first
 *       paint 33-76 ms (openvg), 34-41 ms (raster) after show(); the game is shown again
 *       4-14 ms after view->hide(). Both modes cost the same.
 *   (3) No GL_OUT_OF_MEMORY: the extra 4 MB texture uploaded with GL error 0 after every
 *       close (808 only; the 32 MB phones are still unchecked).
 *   (4) Opening and closing the view sends no Avkon foreground event at all: only the
 *       window visibility events above (and Qt's WindowDeactivate/Activate, FocusOut/In,
 *       Hide/Show on the game). The menu key with the view up gave "view not visible",
 *       "foreground lost", then "foreground gained", "view visible": a pair. So the game's
 *       Foreground tracking sees the menu as "game not visible" and goes inactive
 *       (FOCUS_LOST, then FOCUS_GAINED after the close): PortMenuHost must drop those queued
 *       events (dropQueuedEvents, Task 2) and must not wait for a foreground event.
 *   (5) The End key with the view up: "End key", command 0x100 (EEikCmdExit), the 100 ms
 *       poll left the nested loop within ~110 ms, and the app exited cleanly (openvg).
 *   (6) NEW, not in the questions: the landscape lock is lost once the QML view exists. Making
 *       the view resized the game widget to 360x640 and back; later, turning the phone rotated
 *       the menu and the game to portrait (the user saw it), with 360x640 resizes while the
 *       menu was open and in the game afterwards, in both builds. Menu.qml sets
 *       screen.allowedOrientations = Screen.Landscape in Component.onCompleted, and the view
 *       and the game both have WA_LockLandscapeOrientation: not enough. Task 2 must lock the
 *       orientation for good and verify it on the phone (rotate with the menu open and after
 *       closing it).
 *       Second run (forcing CAknAppUi::SetOrientationL(landscape) at create/show/close): the
 *       lock held until a page was pushed; then QML set screen.allowedOrientations 0 (Default)
 *       and the app UI orientation went to 0, so the menu and the hidden game followed the
 *       sensor. Cause, in the components' Page.qml: a Page's orientationLock defaults to
 *       PageOrientation.Automatic, which sets screen.allowedOrientations = Screen.Default each
 *       time the page activates. After a close that followed rotations, the game drew ~90
 *       frames in ~35 s.
 *       Third run (orientationLock: PageOrientation.LockLandscape on every Page): 3 openings
 *       with pushes and rotations, no resize and no orientation change after start; the user
 *       saw nothing rotate and the game come back at once. After each close the first frame
 *       took 121-154 ms (the spike's own readback and 4 MB probe), then 100 frames in 1.75 s
 *       (60 fps). So the slow return was the rotation, and the fix is the page lock: every
 *       Page in qml/ sets orientationLock: PageOrientation.LockLandscape. The
 *       SetOrientationL calls were never needed once the pages lock (the orientation stayed
 *       2 before each of them); Task 2 doesn't need them.
 *   (7) The 300-frame fps lines are not meaningful here: their windows include the time in
 *       the menu. 55 fps where no menu or rotation fell inside the window.
 * Second run (orientation): only SeparateWindowGameHidden. CAknAppUi::SetOrientationL(landscape)
 * is called after making the view, after showing it and after closing it, the app UI orientation
 * is logged whenever it changes (polled in the game loop and every 100 ms in the menu), with
 * every GL resize, and QML logs screen.currentOrientation/allowedOrientations changes.
 * Third run: every Page has orientationLock: PageOrientation.LockLandscape, and the first 5 s
 * after a close log every frame over 40 ms (draw and swap time) and the frame count.
 * Choice for Task 2: ShowMode SeparateWindowGameHidden (the first combination that kept the
 * context and textures and showed in under 1 s the second time; nothing composites the GL
 * window under the view), graphicsSystem "openvg" (the default: raster was no faster, so
 * main.cpp keeps no setGraphicsSystem call).
 */

#include <QtGui/QApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtOpenGL/QGLWidget>
#include <QtDeclarative/QDeclarativeView>
#include <QtDeclarative/QDeclarativeContext>
#include <QtDeclarative/QDeclarativeError>
#include <QtGui/QGraphicsObject>

#ifdef Q_OS_SYMBIAN
#include <EGL/egl.h>
#include <QtGui/QSymbianEvent>
#include <AknDef.h>
#include <avkon.hrh>
#include <eikon.hrh>
#include <w32std.h>
#include <aknappui.h>
#include <eikenv.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <vector>

// ---------------------------------------------------------------------------
// Log

static FILE* g_log = 0;
static QElapsedTimer g_clock;

static void messageHandler(QtMsgType type, const char* msg)
{
    const char* level = "D";
    if (type == QtWarningMsg) level = "W";
    else if (type == QtCriticalMsg) level = "C";
    else if (type == QtFatalMsg) level = "F";
    const long long ms = g_clock.isValid() ? (long long)g_clock.elapsed() : 0;
    if (g_log) {
        fprintf(g_log, "%8lld %s %s\n", ms, level, msg);
        fflush(g_log);
    }
    if (type == QtFatalMsg) abort();
}

static void openLog()
{
#ifdef SPIKE_RASTER
#define SPIKE_LOG_NAME "menuspike-raster.log"
#else
#define SPIKE_LOG_NAME "menuspike.log"
#endif
    static const char* const paths[] = {
#ifdef Q_OS_SYMBIAN
        "F:/" SPIKE_LOG_NAME, "E:/" SPIKE_LOG_NAME, "C:/Data/" SPIKE_LOG_NAME,
#else
        SPIKE_LOG_NAME,
#endif
        0
    };
    for (int i = 0; paths[i]; ++i) {
        g_log = fopen(paths[i], "w");
        if (g_log) {
            qInstallMsgHandler(messageHandler);
            qDebug("Spike: log %s", paths[i]);
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Orientation (second run): who drops the landscape lock, and does forcing it back hold?
// CAknAppUiBase::TAppUiOrientation: 0 unspecified, 1 portrait, 2 landscape, 3 automatic.

static int appUiOrientation()
{
#ifdef Q_OS_SYMBIAN
    CEikonEnv* env = CEikonEnv::Static();
    CAknAppUi* appUi = env ? static_cast<CAknAppUi*>(env->AppUi()) : 0;
    return appUi ? (int)appUi->Orientation() : -1;
#else
    return 2;
#endif
}

static int g_lastOrientation = -2;

// Logs the app UI orientation when it differs from the last one seen.
static void checkOrientation(const char* where)
{
    const int o = appUiOrientation();
    if (o != g_lastOrientation) {
        qDebug("Spike: app UI orientation %d (was %d), seen %s", o, g_lastOrientation, where);
        g_lastOrientation = o;
    }
}

static void forceLandscape(const char* why)
{
    checkOrientation(why);
#ifdef Q_OS_SYMBIAN
    CEikonEnv* env = CEikonEnv::Static();
    CAknAppUi* appUi = env ? static_cast<CAknAppUi*>(env->AppUi()) : 0;
    if (!appUi) return;
    TRAPD(err, appUi->SetOrientationL(CAknAppUiBase::EAppUiOrientationLandscape));
    qDebug("Spike: forced landscape %s, error %d, orientation now %d", why, (int)err, appUiOrientation());
    g_lastOrientation = appUiOrientation();
#endif
}

static const char* eventName(QEvent::Type t)
{
    switch (t) {
    case QEvent::WindowActivate: return "WindowActivate";
    case QEvent::WindowDeactivate: return "WindowDeactivate";
    case QEvent::Show: return "Show";
    case QEvent::Hide: return "Hide";
    case QEvent::FocusIn: return "FocusIn";
    case QEvent::FocusOut: return "FocusOut";
    case QEvent::Close: return "Close";
    case QEvent::ApplicationActivate: return "ApplicationActivate";
    case QEvent::ApplicationDeactivate: return "ApplicationDeactivate";
    default: return 0;
    }
}

// ---------------------------------------------------------------------------
// Textures

static const int kCells = 24;
static const int kCols = 6;
static const int kRows = 4;
static const int kTexSize = 512;

static void cellColour(int i, unsigned char rgb[3])
{
    rgb[0] = (unsigned char)((i * 41 + 20) & 255);
    rgb[1] = (unsigned char)((i * 97 + 60) & 255);
    rgb[2] = (unsigned char)((i * 151 + 100) & 255);
}

// ---------------------------------------------------------------------------
// GL widget

class SpikeGL : public QGLWidget
{
public:
    SpikeGL()
        : m_program(0), m_tintLoc(-1), m_rectLoc(-1), m_white(0), m_glReady(false),
          m_openRequested(false), m_quit(false)
    {
        setAutoBufferSwap(false);
        setAttribute(Qt::WA_AcceptTouchEvents);
        setFocusPolicy(Qt::StrongFocus);
#ifdef Q_OS_SYMBIAN
        setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
    }

    bool glReady() const { return m_glReady; }
    bool takeOpenRequest() { const bool r = m_openRequested; m_openRequested = false; return r; }
    bool quitRequested() const { return m_quit; }
    void requestQuit() { if (!m_quit) qDebug("Spike: quit requested"); m_quit = true; }

    void uploadTextures()
    {
        makeCurrent();
        std::vector<unsigned char> pixels(kTexSize * kTexSize * 4);
        QElapsedTimer t;
        t.start();
        for (int i = 0; i < kCells; ++i) {
            unsigned char rgb[3];
            cellColour(i, rgb);
            for (int p = 0; p < kTexSize * kTexSize; ++p) {
                pixels[p * 4] = rgb[0];
                pixels[p * 4 + 1] = rgb[1];
                pixels[p * 4 + 2] = rgb[2];
                pixels[p * 4 + 3] = 255;
            }
            GLuint tex = 0;
            glGenTextures(1, &tex);
            glBindTexture(GL_TEXTURE_2D, tex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kTexSize, kTexSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
            const GLenum err = glGetError();
            if (err != GL_NO_ERROR) qDebug("Spike: texture %d upload GL error 0x%04x", i, (unsigned)err);
            m_textures.push_back(tex);
        }
        static const unsigned char white[16 * 4] = {
            255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255,
            255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255,
            255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255,
            255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255
        };
        glGenTextures(1, &m_white);
        glBindTexture(GL_TEXTURE_2D, m_white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
        qDebug("Spike: uploaded %d textures of %dx%d RGBA (%d MB) in %lld ms, GL error 0x%04x",
               kCells, kTexSize, kTexSize, kCells * kTexSize * kTexSize * 4 / (1024 * 1024),
               (long long)t.elapsed(), (unsigned)glGetError());
    }

    // Draws the grid (and the white corner square). No swap.
    void drawFrame(int frame)
    {
        makeCurrent();
        glViewport(0, 0, width(), height());
        const float pulse = (float)(frame % 120) / 120.0f;
        glClearColor(0.1f + 0.2f * pulse, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!m_program) return;
        glUseProgram(m_program);
        glUniform4f(m_tintLoc, 1.0f, 1.0f, 1.0f, 1.0f);
        const float cw = 2.0f / kCols;
        const float ch = 2.0f / kRows;
        for (int i = 0; i < kCells && i < (int)m_textures.size(); ++i) {
            const int col = i % kCols;
            const int row = i / kCols;
            // Cells are inset so the (pulsing) clear colour shows between them.
            drawRect(m_textures[i], -1.0f + col * cw + 0.01f, -1.0f + row * ch + 0.01f, cw - 0.02f, ch - 0.02f);
        }
        // The "gear": a white square in the top right corner (80x80 px).
        const float sw = 160.0f / width();
        const float sh = 160.0f / height();
        drawRect(m_white, 1.0f - sw - 0.02f, 1.0f - sh - 0.03f, sw, sh);
        const GLenum err = glGetError();
        if (err != GL_NO_ERROR) qDebug("Spike: GL error 0x%04x at frame %d", (unsigned)err, frame);
    }

    // Reads the centre pixel of every cell of the frame just drawn (before the swap)
    // and compares it with its texture's colour. Returns the number of wrong cells.
    int checkCells()
    {
        int wrong = 0;
        for (int i = 0; i < kCells; ++i) {
            const int col = i % kCols;
            const int row = i / kCols;
            const int x = (int)((col + 0.5f) * width() / kCols);
            const int y = (int)((row + 0.5f) * height() / kRows);
            unsigned char px[4] = { 0, 0, 0, 0 };
            glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
            unsigned char rgb[3];
            cellColour(i, rgb);
            bool ok = true;
            for (int c = 0; c < 3; ++c) {
                if (abs((int)px[c] - (int)rgb[c]) > 10) ok = false;
            }
            if (!ok) {
                ++wrong;
                qDebug("Spike: cell %d is %d,%d,%d, expected %d,%d,%d", i, px[0], px[1], px[2], rgb[0], rgb[1], rgb[2]);
            }
        }
        return wrong;
    }

    void logContext(const char* when)
    {
        const bool valid = isValid() && context() && context()->isValid();
        if (valid) makeCurrent();
#ifdef Q_OS_SYMBIAN
        const bool current = eglGetCurrentContext() != EGL_NO_CONTEXT;
        const unsigned eglError = (unsigned)eglGetError();
#else
        const bool current = true;
        const unsigned eglError = 0x3000;
#endif
        const unsigned glError = (unsigned)glGetError();
        int textures = 0;
        for (size_t i = 0; i < m_textures.size(); ++i) {
            if (glIsTexture(m_textures[i])) ++textures;
        }
        qDebug("Spike: context %s: isValid %d, eglGetCurrentContext %d, EGL error 0x%x, glGetError 0x%04x, "
               "glIsTexture %d of %d",
               when, valid ? 1 : 0, current ? 1 : 0, eglError, glError, textures, (int)m_textures.size());
    }

    // Uploads one 1024x1024 RGBA texture (4 MB), logs the GL error, deletes it.
    void probeExtraMemory()
    {
        makeCurrent();
        while (glGetError() != GL_NO_ERROR) {}
        std::vector<unsigned char> pixels(1024 * 1024 * 4, 128);
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 1024, 0, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
        const GLenum err = glGetError();
        glDeleteTextures(1, &tex);
        qDebug("Spike: extra 4 MB texture: GL error 0x%04x%s", (unsigned)err,
               err == GL_OUT_OF_MEMORY ? " (GL_OUT_OF_MEMORY)" : "");
    }

protected:
    void initializeGL()
    {
        qDebug("Spike: initializeGL, renderer %s, version %s", (const char*)glGetString(GL_RENDERER),
               (const char*)glGetString(GL_VERSION));
        static const char* vs =
            "attribute vec2 pos;\n"
            "uniform vec4 rect;\n"
            "varying vec2 uv;\n"
            "void main() {\n"
            "  uv = pos;\n"
            "  gl_Position = vec4(rect.xy + pos * rect.zw, 0.0, 1.0);\n"
            "}\n";
        static const char* fs =
            "precision mediump float;\n"
            "uniform sampler2D tex;\n"
            "uniform vec4 tint;\n"
            "varying vec2 uv;\n"
            "void main() { gl_FragColor = texture2D(tex, uv) * tint; }\n";
        const GLuint v = compile(GL_VERTEX_SHADER, vs);
        const GLuint f = compile(GL_FRAGMENT_SHADER, fs);
        if (v && f) {
            m_program = glCreateProgram();
            glAttachShader(m_program, v);
            glAttachShader(m_program, f);
            glBindAttribLocation(m_program, 0, "pos");
            glLinkProgram(m_program);
            GLint ok = 0;
            glGetProgramiv(m_program, GL_LINK_STATUS, &ok);
            if (!ok) {
                char info[512];
                glGetProgramInfoLog(m_program, sizeof(info), 0, info);
                qDebug("Spike: link failed: %s", info);
                glDeleteProgram(m_program);
                m_program = 0;
            } else {
                m_tintLoc = glGetUniformLocation(m_program, "tint");
                m_rectLoc = glGetUniformLocation(m_program, "rect");
                glUseProgram(m_program);
                glUniform1i(glGetUniformLocation(m_program, "tex"), 0);
            }
        }
        m_glReady = true;
    }
    void resizeGL(int w, int h)
    {
        qDebug("Spike: GL widget resized %dx%d, app UI orientation %d", w, h, appUiOrientation());
    }
    void paintGL() {}

    bool event(QEvent* e)
    {
        const QEvent::Type t = e->type();
        if (t == QEvent::TouchBegin) {
            const QList<QTouchEvent::TouchPoint>& pts = static_cast<QTouchEvent*>(e)->touchPoints();
            if (!pts.isEmpty()) tapAt(pts.at(0).pos().x(), pts.at(0).pos().y());
            e->accept();
            return true;
        }
        if (t == QEvent::TouchUpdate || t == QEvent::TouchEnd) {
            e->accept();
            return true;
        }
        if (t == QEvent::MouseButtonPress || t == QEvent::MouseButtonRelease || t == QEvent::MouseMove ||
            t == QEvent::MouseButtonDblClick) {
            // Synthesized from touch on the phone; the touch events are used.
#ifndef Q_OS_SYMBIAN
            if (t == QEvent::MouseButtonPress) {
                QMouseEvent* me = static_cast<QMouseEvent*>(e);
                tapAt(me->x(), me->y());
            }
#endif
            e->accept();
            return true;
        }
        if (t == QEvent::Close) {
            qDebug("Spike: game Close");
            requestQuit();
        }
        const char* name = eventName(t);
        if (name) qDebug("Spike: game %s (active window %d)", name, isActiveWindow() ? 1 : 0);
        return QGLWidget::event(e);
    }

private:
    GLuint m_program;
    GLint m_tintLoc;
    GLint m_rectLoc;
    GLuint m_white;
    std::vector<GLuint> m_textures;
    bool m_glReady;
    bool m_openRequested;
    bool m_quit;

    void tapAt(qreal x, qreal y)
    {
        if (x > width() - 120 && y < 120) {
            qDebug("Spike: corner tapped");
            m_openRequested = true;
        }
    }

    void drawRect(GLuint tex, float x, float y, float w, float h)
    {
        static const GLfloat quad[] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f };
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform4f(m_rectLoc, x, y, w, h);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
        glEnableVertexAttribArray(0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    GLuint compile(GLenum type, const char* src)
    {
        const GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, 0);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char info[512];
            glGetShaderInfoLog(s, sizeof(info), 0, info);
            qDebug("Spike: shader compile failed: %s", info);
            glDeleteShader(s);
            return 0;
        }
        return s;
    }
};

// ---------------------------------------------------------------------------
// The `spike` context property and the view's event logger

class SpikeApi : public QObject
{
    Q_OBJECT
public:
    SpikeApi() {}
    Q_INVOKABLE void close()
    {
        qDebug("Spike: QML asked to close");
        emit closeRequested();
    }
signals:
    void closeRequested();
};

class ViewWatcher : public QObject
{
public:
    ViewWatcher() : m_waitingForPaint(false) {}
    void armPaint() { m_waitingForPaint = true; m_shown.start(); }
    bool painted() const { return !m_waitingForPaint; }
    qint64 sinceShow() const { return m_shown.elapsed(); }

protected:
    bool eventFilter(QObject* obj, QEvent* e)
    {
        const QEvent::Type t = e->type();
        if (t == QEvent::Paint && m_waitingForPaint) {
            m_waitingForPaint = false;
            qDebug("Spike: view first paint %lld ms after show()", (long long)m_shown.elapsed());
        } else {
            const char* name = eventName(t);
            if (name && obj->isWidgetType() && static_cast<QWidget*>(obj)->isWindow()) {
                qDebug("Spike: view %s", name);
            }
        }
        return false;
    }

private:
    bool m_waitingForPaint;
    QElapsedTimer m_shown;
};

// ---------------------------------------------------------------------------
// Application: Avkon events (the same cases as GameApplication)

class SpikeApplication : public QApplication
{
public:
    SpikeApplication(int& argc, char** argv) : QApplication(argc, argv), m_game(0), m_view(0) {}
    void setWindows(SpikeGL* game, QWidget* view) { m_game = game; m_view = view; }
#ifdef Q_OS_SYMBIAN
    bool symbianEventFilter(const QSymbianEvent* event)
    {
        if (m_game && event->type() == QSymbianEvent::CommandEvent) {
            const int command = event->command();
            qDebug("Spike: Avkon command 0x%x", command);
            if (command == EEikCmdExit || command == EAknCmdExit || command == EAknSoftkeyExit) {
                m_game->requestQuit();
                return true;
            }
        } else if (m_game && event->type() == QSymbianEvent::WindowServerEvent) {
            const TWsEvent* ws = event->windowServerEvent();
            const TInt type = ws->Type();
            if (type == KAknUidValueEndKeyCloseEvent || type == KAknShutOrHideApp) {
                qDebug("Spike: Avkon %s", type == KAknShutOrHideApp ? "shut or hide" : "End key");
                m_game->requestQuit();
            } else if (type == KAknFullOrPartialForegroundLost || type == KAknFullOrPartialForegroundGained) {
                qDebug("Spike: Avkon foreground %s", type == KAknFullOrPartialForegroundGained ? "gained" : "lost");
            } else if (type == EEventWindowVisibilityChanged) {
                const TUint flags = ws->VisibilityChanged()->iFlags;
                const bool visible = !(flags & TWsVisibilityChangedEvent::ENotVisible);
                const char* who = "other";
                if (ws->Handle() == (TUint32)m_game->winId()) who = "game";
                else if (m_view && ws->Handle() == (TUint32)m_view->winId()) who = "view";
                qDebug("Spike: Avkon %s window %s (0x%x)", who, visible ? "visible" : "not visible", (unsigned)flags);
            }
        }
        return QApplication::symbianEventFilter(event);
    }
#endif

private:
    SpikeGL* m_game;
    QWidget* m_view;
};

// ---------------------------------------------------------------------------
// Menu

enum ShowMode { SeparateWindowGameHidden, SeparateWindowGameShown };

static const char* modeName(ShowMode m)
{
    return m == SeparateWindowGameHidden ? "SeparateWindowGameHidden" : "SeparateWindowGameShown";
}

struct Menu {
    Menu() : view(0), api(0), watcher(0), openings(0) {}
    QDeclarativeView* view;
    SpikeApi* api;
    ViewWatcher* watcher;
    int openings;
};

static void openMenu(SpikeApplication& app, SpikeGL& game, Menu& menu)
{
    // Second run: Task 0 chose SeparateWindowGameHidden.
    const ShowMode mode = SeparateWindowGameHidden;
    ++menu.openings;
    qDebug("Spike: opening %d, mode %s", menu.openings, modeName(mode));
    game.logContext("before opening");

    QElapsedTimer total;
    total.start();
    if (!menu.view) {
        QElapsedTimer t;
        t.start();
        menu.api = new SpikeApi;
        menu.watcher = new ViewWatcher;
        menu.view = new QDeclarativeView;
#ifdef Q_OS_SYMBIAN
        menu.view->setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
        menu.view->setResizeMode(QDeclarativeView::SizeRootObjectToView);
        menu.view->rootContext()->setContextProperty("spike", menu.api);
        menu.view->installEventFilter(menu.watcher);
        menu.view->viewport()->installEventFilter(menu.watcher);
        menu.view->setSource(QUrl(QLatin1String("qrc:/Menu.qml")));
        const QList<QDeclarativeError> errors = menu.view->errors();
        for (int i = 0; i < errors.size(); ++i) qDebug("Spike: QML error %s", errors.at(i).toString().toUtf8().constData());
        app.setWindows(&game, menu.view);
        qDebug("Spike: view created and QML loaded in %lld ms", (long long)t.elapsed());
        forceLandscape("after creating the view");
    } else if (menu.view->rootObject()) {
        QMetaObject::invokeMethod(menu.view->rootObject(), "reset");
    }

    QEventLoop loop;
    QObject::connect(menu.api, SIGNAL(closeRequested()), &loop, SLOT(quit()));
    // Leaves the loop on a quit request (End key, task switcher close).
    QTimer quitPoll;
    quitPoll.setInterval(100);
    quitPoll.start();
    struct QuitWatcher : public QObject {
        SpikeGL* game;
        QEventLoop* loop;
        bool eventFilter(QObject*, QEvent* e)
        {
            if (e->type() == QEvent::Timer) {
                checkOrientation("while the menu is open");
                if (game->quitRequested()) loop->quit();
            }
            return false;
        }
    } quitWatcher;
    quitWatcher.game = &game;
    quitWatcher.loop = &loop;
    quitPoll.installEventFilter(&quitWatcher);

    if (mode == SeparateWindowGameHidden) game.hide();
    menu.watcher->armPaint();
    menu.view->showFullScreen();
    menu.view->activateWindow();
    forceLandscape("after showing the view");
    if (!game.quitRequested()) loop.exec();
    if (!menu.watcher->painted()) qDebug("Spike: view never painted (%lld ms)", (long long)menu.watcher->sinceShow());

    QElapsedTimer t;
    t.start();
    menu.view->hide();
    game.showFullScreen();
    game.activateWindow();
    qDebug("Spike: menu closed after %lld ms open, game shown again in %lld ms", (long long)total.elapsed(),
           (long long)t.elapsed());
    forceLandscape("after closing the view");
    game.logContext("right after closing");
}

// ---------------------------------------------------------------------------

int main(int argc, char** argv)
{
    g_clock.start();
#ifdef SPIKE_RASTER
    QApplication::setGraphicsSystem("raster");
#endif
    SpikeApplication app(argc, argv);
    openLog();
#ifdef SPIKE_RASTER
    qDebug("Spike: graphics system raster");
#else
    qDebug("Spike: graphics system default (openvg)");
#endif

    SpikeGL game;
    app.setWindows(&game, 0);
    game.showFullScreen();
    // Wait for the GL context and a landscape size (the first resize can be portrait).
    while (!game.quitRequested() && (!game.glReady() || game.width() <= game.height())) {
        app.processEvents();
        if (g_clock.elapsed() > 10000) break;
    }
    qDebug("Spike: game window %dx%d", game.width(), game.height());
    game.uploadTextures();
    game.logContext("after upload");
    checkOrientation("at start");

    Menu menu;
    int frame = 0;
    bool checkNextFrame = false;
    QElapsedTimer fps;
    fps.start();
    int fpsFrames = 0;
    // Frame timing for the first 5 s after a close (second run: the game took long to come back).
    QElapsedTimer sinceClose;
    int framesSinceClose = -1;
    int skippedInactive = 0;
    while (!game.quitRequested()) {
        if (!game.isActiveWindow() || !game.isVisible()) {
            QTimer wake;
            wake.setSingleShot(true);
            wake.start(100);
            app.processEvents(QEventLoop::WaitForMoreEvents);
        }
        app.processEvents();
        checkOrientation("in the game");
        if (game.quitRequested()) break;
        if (game.takeOpenRequest()) {
            openMenu(app, game, menu);
            checkNextFrame = true;
            sinceClose.restart();
            framesSinceClose = 0;
            continue;
        }
        if (!game.isActiveWindow() || !game.isVisible()) {
            ++skippedInactive;
            continue;
        }
        QElapsedTimer frameTime;
        frameTime.start();
        game.drawFrame(frame++);
        if (checkNextFrame) {
            checkNextFrame = false;
            const int wrong = game.checkCells();
            qDebug("Spike: first frame after closing: %d of %d cells wrong", wrong, kCells);
            game.probeExtraMemory();
            game.logContext("after the first frame");
        }
        const qint64 drawMs = frameTime.elapsed();
        game.swapBuffers();
        const qint64 frameMs = frameTime.elapsed();
        if (framesSinceClose >= 0) {
            ++framesSinceClose;
            if (frameMs > 40) {
                qDebug("Spike: frame %d after closing (%lld ms after): draw %lld ms, swap %lld ms, %d loops skipped while inactive",
                       framesSinceClose, (long long)sinceClose.elapsed(), (long long)drawMs,
                       (long long)(frameMs - drawMs), skippedInactive);
            }
            if (sinceClose.elapsed() > 5000) {
                qDebug("Spike: %d frames in the 5 s after closing, %d loops skipped while inactive", framesSinceClose,
                       skippedInactive);
                framesSinceClose = -1;
            }
        }
        skippedInactive = 0;
#ifdef Q_OS_SYMBIAN
        const EGLint swapError = eglGetError();
        if (swapError != EGL_SUCCESS) qDebug("Spike: swap EGL error 0x%x", (unsigned)swapError);
#endif
        if (++fpsFrames == 300) {
            qDebug("Spike: %.1f fps", fpsFrames * 1000.0 / (double)fps.elapsed());
            fpsFrames = 0;
            fps.restart();
        }
    }
    qDebug("Spike: exit after %d openings", menu.openings);
    delete menu.view;
    delete menu.api;
    delete menu.watcher;
    return 0;
}

#include "main.moc"
