/*
 * Redbound Symbian port, plan Task 0: device spike. Throwaway; deleted in Task 11.
 *
 * Checks, on a real Symbian^3/Anna/Belle phone, the assumptions the port rests on:
 *   - a QGLWidget gives a GLES2 context we can draw into from our own loop that pumps
 *     QCoreApplication::processEvents() once per frame (no QApplication::exec()),
 *   - which touch / mouse / key events Qt actually delivers, and their key codes,
 *   - QAccelerometer axes in landscape,
 *   - QFeedbackHapticsEffect vibration,
 *   - QAudioOutput in pull mode (440 Hz sine, 250 ms buffer) while the loop runs,
 *   - QMediaPlayer playing an MP3 file,
 *   - going to the background (menu key) and coming back.
 *
 * The loop runs for 60 s of drawing (frames while the window is inactive don't count;
 * it then draws nothing and waits 100 ms per turn), or until the window is closed.
 * The triangle turns red while a finger is down and is moved by the raw accelerometer
 * x/y, so the user can see input arriving. An application-wide event filter logs every
 * touch/mouse/key event and the object it was sent to.
 * The log goes to F:/glspike.log, else E:/glspike.log, else C:/Data/glspike.log.
 * The MP3 is looked for as <drive>/Redbound/test.mp3 for F:, E:, C:/Data.
 *
 * FINDINGS (three runs on a Nokia 808, Belle, Qt runtime 4.8.1, built against 4.7.4):
 *   - processEvents() once per frame from our own loop works: no ViewSrv panic over 83 s,
 *     about 59 fps (swap is vsynced, ~16.4 ms per frame). The first frames after start are
 *     up to 270 ms long while QMediaPlayer opens the MP3.
 *   - Window size: the first RESIZE can be portrait (360x640) and is followed by the
 *     landscape one (640x360) when WA_LockLandscapeOrientation applies. Wait for w > h.
 *   - Touch: QTouchEvent arrives on the QGLWidget (point ids from 0, the second finger is
 *     id 1, isPrimary() on the first), each followed by a synthesized QMouseEvent for the
 *     primary point. Quick second taps come as MouseButtonDblClick, not MousePress. Use the
 *     touch events only and ignore the mouse ones while touch events come.
 *   - Keys: the 808 has no d-pad or keypad. The menu key arrives (when it reaches the app
 *     at all) as Qt::Key_Menu (0x01000055), nativeScanCode 180, nativeVirtualKey 63570
 *     (EKeyApplication0), with auto-repeat. Map Qt::Key_Menu -> KEY_MENU as well as
 *     Qt::Key_Context1. Keypad/select/back are still unverified (no such phone yet).
 *   - Accelerometer: QAccelerometer (sym.accelerometer) gives the device's natural (portrait)
 *     axes in m/s^2, +g on the axis pointing up (flat, face up: z ~ +9). Held upright in our
 *     locked landscape, x ~ +7.9, so the portrait right edge is the top: this is SDL/Android's
 *     SDL_ORIENTATION_LANDSCAPE (not flipped). Platform::readTilt can pass x, y, z through
 *     unchanged and PlayerInput::readTilt's maths (sign = +1) stays. Derived from that: tilt
 *     right (right side down) gives y > 0, top edge away gives x < 0. Confirm by feel in
 *     Task 6's device check (controls.tilt_invert_x/y exist if it is the other way round).
 *   - Haptics: QFeedbackHapticsEffect (50 ms, intensity 1.0) works, state Running (2) right
 *     after start(); the user felt it.
 *   - QAudioOutput, pull mode, 44100 Hz stereo s16le: setBufferSize(44100) (250 ms) is granted
 *     as is, periodSize() == bufferSize(), the device reads 16 KB at a time. Fed only from
 *     processEvents(), it stayed ActiveState with no underrun; processed time keeps pace with
 *     wall time (~280 ms behind, the buffer). The beep was clean. 250 ms is enough.
 *   - QMediaPlayer plays an MP3 (286 s track) from F:. setMedia() prints two harmless Qt
 *     warnings ("Object::disconnect: Unexpected null parameter", "postEvent: Unexpected null
 *     receiver").
 *   - Background and back (6 times): WindowDeactivate + FocusOut, then WindowActivate + FocusIn.
 *     Afterwards isValid() 1, glGetError 0, eglGetCurrentContext non-null, drawing resumes.
 *     The audio keeps playing in the background (pause it in Task 10).
 *   - The red End key does not close the app: it only goes to the background, and no
 *     QEvent::Close reaches the widget (Symbisend closes, as it runs exec()). Hypothesis for
 *     Task 10: Avkon turns it into EEikCmdExit, which Qt answers with qApp->exit(); with no
 *     exec() running that only sets the thread's quitNow flag, so every later
 *     QEventLoop::exec() returns -1 at once. That matches the 43842 loops for 2793 frames:
 *     the 100 ms waits while inactive stopped waiting. Task 10: detect it (a
 *     QEventLoop::exec() returning -1, or QApplication::symbianEventFilter for
 *     EEikCmdExit / KAknUidValueEndKeyCloseEvent) and turn it into QUIT. Don't wait with
 *     QEventLoop::exec() in the loop.
 *   - After two of the returns, frames took ~790 ms each (every other frame) while Qt said
 *     the window was active, for 4 s once and until the end once. Likely the window was
 *     active but not on screen (after the End key, or under the lock screen), with
 *     eglSwapBuffers throttled. Task 10: treat it as inactive (a visibility event through
 *     symbianEventFilter, or several swaps over 500 ms in a row).
 *   - GL: Broadcom "VideoCore IV HW", OpenGL ES 2.0, GLSL ES 1.00, GL_MAX_TEXTURE_SIZE 2048,
 *     EGL config RGBA8888 + 24-bit depth, double buffered. Extensions: ETC1, paletted, NPOT,
 *     depth24, half-float vertices, EGL_image, BGRA8888. No PVRTC: decode on the CPU (Task 9).
 */

#include <QtGui/QApplication>
#include <QtGui/QDesktopWidget>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QIODevice>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtOpenGL/QGLWidget>

#include <QAccelerometer>
#include <QAudioFormat>
#include <QAudioOutput>
#include <QFeedbackHapticsEffect>
#include <QMediaPlayer>
#include <QMediaContent>

#ifdef Q_OS_SYMBIAN
#include <EGL/egl.h>
#endif

#include <math.h>
#include <stdio.h>
#include <string.h>

QTM_USE_NAMESPACE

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
    long long ms = g_clock.isValid() ? (long long)g_clock.elapsed() : 0;
    if (g_log) {
        fprintf(g_log, "%8lld %s %s\n", ms, level, msg);
        fflush(g_log);
    }
    if (type == QtFatalMsg) abort();
}

static void openLog()
{
    static const char* const paths[] = {
#ifdef Q_OS_SYMBIAN
        "F:/glspike.log", "E:/glspike.log", "C:/Data/glspike.log",
#else
        "glspike.log",
#endif
        0
    };
    for (int i = 0; paths[i]; ++i) {
        g_log = fopen(paths[i], "w");
        if (g_log) {
            qInstallMsgHandler(messageHandler);
            qDebug("Log: writing to %s", paths[i]);
            return;
        }
    }
}

static QString findMp3()
{
    static const char* const paths[] = {
#ifdef Q_OS_SYMBIAN
        "F:/Redbound/test.mp3", "E:/Redbound/test.mp3", "C:/Data/Redbound/test.mp3",
#else
        "test.mp3",
#endif
        0
    };
    for (int i = 0; paths[i]; ++i) {
        if (QFile::exists(QString::fromLatin1(paths[i]))) return QString::fromLatin1(paths[i]);
    }
    return QString();
}

// ---------------------------------------------------------------------------
// Sine source for QAudioOutput (pull mode): 440 Hz, stereo, 16-bit signed LE.

class SineDevice : public QIODevice
{
public:
    SineDevice() : m_phase(0.0), m_reads(0), m_bytes(0), m_maxRequest(0)
    {
    }

    qint64 bytesAvailable() const { return 1 << 20; }
    bool isSequential() const { return true; }

    int reads() const { return m_reads; }
    long long bytes() const { return m_bytes; }
    qint64 maxRequest() const { return m_maxRequest; }

protected:
    qint64 readData(char* data, qint64 maxSize)
    {
        const qint64 frames = maxSize / 4;
        short* out = reinterpret_cast<short*>(data);
        const double step = 2.0 * 3.14159265358979 * 440.0 / 44100.0;
        for (qint64 i = 0; i < frames; ++i) {
            short s = (short)(sin(m_phase) * 8000.0);
            out[i * 2] = s;
            out[i * 2 + 1] = s;
            m_phase += step;
            if (m_phase > 2.0 * 3.14159265358979) m_phase -= 2.0 * 3.14159265358979;
        }
        ++m_reads;
        m_bytes += frames * 4;
        if (maxSize > m_maxRequest) m_maxRequest = maxSize;
        return frames * 4;
    }

    qint64 writeData(const char*, qint64) { return 0; }

private:
    double m_phase;
    int m_reads;
    long long m_bytes;
    qint64 m_maxRequest;
};

// ---------------------------------------------------------------------------
// Signal logger for audio, media and haptics objects.

class Monitor : public QObject
{
    Q_OBJECT
public:
    explicit Monitor(QObject* parent = 0) : QObject(parent) {}

public slots:
    void audioState(QAudio::State s)
    {
        QAudioOutput* out = qobject_cast<QAudioOutput*>(sender());
        qDebug("Audio: state %d, error %d", (int)s, out ? (int)out->error() : -1);
    }
    void mediaState(QMediaPlayer::State s) { qDebug("Music: state %d", (int)s); }
    void mediaStatus(QMediaPlayer::MediaStatus s) { qDebug("Music: media status %d", (int)s); }
    void mediaError(QMediaPlayer::Error e)
    {
        QMediaPlayer* p = qobject_cast<QMediaPlayer*>(sender());
        qDebug("Music: error %d (%s)", (int)e, p ? p->errorString().toUtf8().constData() : "");
    }
    void mediaDuration(qint64 d) { qDebug("Music: duration %lld ms", (long long)d); }
    void hapticsError(QFeedbackEffect::ErrorType e) { qDebug("Haptics: error %d", (int)e); }
};

// ---------------------------------------------------------------------------
// GL widget: logs input, draws a rotating triangle on demand.

static const char* typeName(QEvent::Type t)
{
    switch (t) {
    case QEvent::TouchBegin: return "TouchBegin";
    case QEvent::TouchUpdate: return "TouchUpdate";
    case QEvent::TouchEnd: return "TouchEnd";
    case QEvent::MouseButtonPress: return "MousePress";
    case QEvent::MouseMove: return "MouseMove";
    case QEvent::MouseButtonRelease: return "MouseRelease";
    case QEvent::MouseButtonDblClick: return "MouseDblClick";
    case QEvent::KeyPress: return "KeyPress";
    case QEvent::KeyRelease: return "KeyRelease";
    case QEvent::FocusIn: return "FocusIn";
    case QEvent::FocusOut: return "FocusOut";
    case QEvent::WindowActivate: return "WindowActivate";
    case QEvent::WindowDeactivate: return "WindowDeactivate";
    case QEvent::ActivationChange: return "ActivationChange";
    case QEvent::Show: return "Show";
    case QEvent::Hide: return "Hide";
    case QEvent::Close: return "Close";
    case QEvent::Resize: return "Resize";
    case QEvent::ApplicationActivate: return "ApplicationActivate";
    case QEvent::ApplicationDeactivate: return "ApplicationDeactivate";
    default: return 0;
    }
}

class GlobalFilter : public QObject
{
public:
    GlobalFilter() : m_count(0) {}
    int count() const { return m_count; }

protected:
    bool eventFilter(QObject* obj, QEvent* e)
    {
        const QEvent::Type t = e->type();
        if (t == QEvent::TouchBegin || t == QEvent::TouchUpdate || t == QEvent::TouchEnd ||
            t == QEvent::MouseButtonPress || t == QEvent::MouseButtonRelease ||
            t == QEvent::MouseButtonDblClick || t == QEvent::KeyPress || t == QEvent::KeyRelease) {
            ++m_count;
            qDebug("Filter: %s to %s '%s'", typeName(t), obj->metaObject()->className(),
                   obj->objectName().toUtf8().constData());
        }
        return false;
    }

private:
    int m_count;
};

class SpikeWidget : public QGLWidget
{
public:
    SpikeWidget()
        : m_program(0), m_angleLoc(-1), m_haptics(0), m_quit(false), m_touchEvents(0),
          m_mouseEvents(0), m_glReady(false), m_colorLoc(-1), m_offsetLoc(-1), m_fingers(0),
          m_offsetX(0.0f), m_offsetY(0.0f)
    {
        setAutoBufferSwap(false);
        setAttribute(Qt::WA_AcceptTouchEvents);
        setFocusPolicy(Qt::StrongFocus);
#ifdef Q_OS_SYMBIAN
        setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
    }

    void setHaptics(QFeedbackHapticsEffect* h) { m_haptics = h; }
    bool quitRequested() const { return m_quit; }
    int touchEvents() const { return m_touchEvents; }
    int mouseEvents() const { return m_mouseEvents; }
    bool glReady() const { return m_glReady; }
    void setOffset(float x, float y) { m_offsetX = x; m_offsetY = y; }

    void drawFrame(int frame)
    {
        makeCurrent();
        float t = frame / 60.0f;
        glViewport(0, 0, width(), height());
        glClearColor(0.5f + 0.5f * (float)sin(t), 0.5f + 0.5f * (float)sin(t + 2.1f),
                     0.5f + 0.5f * (float)sin(t + 4.2f), 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (m_program) {
            static const GLfloat verts[] = { 0.0f, 0.6f, -0.5f, -0.4f, 0.5f, -0.4f };
            glUseProgram(m_program);
            glUniform1f(m_angleLoc, t);
            glUniform2f(m_offsetLoc, m_offsetX, m_offsetY);
            if (m_fingers > 0) glUniform4f(m_colorLoc, 1.0f, 0.0f, 0.0f, 1.0f);
            else glUniform4f(m_colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
            glEnableVertexAttribArray(0);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) qDebug("GL: error 0x%04x at frame %d", (unsigned)err, frame);
        swapBuffers();
    }

    void logContext(const char* when)
    {
        makeCurrent();
        GLenum err = glGetError();
#ifdef Q_OS_SYMBIAN
        void* egl = (void*)eglGetCurrentContext();
#else
        void* egl = 0;
#endif
        qDebug("GL: context check (%s): isValid %d, glGetError 0x%04x, eglGetCurrentContext %p",
               when, isValid() ? 1 : 0, (unsigned)err, egl);
    }

protected:
    void initializeGL()
    {
        qDebug("GL: initializeGL, format: double buffer %d, depth %d, rgba %d, alpha %d",
               format().doubleBuffer() ? 1 : 0, format().depthBufferSize(), format().rgba() ? 1 : 0,
               format().alpha() ? 1 : 0);
        qDebug("GL: vendor %s", (const char*)glGetString(GL_VENDOR));
        qDebug("GL: renderer %s", (const char*)glGetString(GL_RENDERER));
        qDebug("GL: version %s", (const char*)glGetString(GL_VERSION));
        qDebug("GL: shading language %s", (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));
        qDebug("GL: extensions %s", (const char*)glGetString(GL_EXTENSIONS));
        GLint maxTex = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTex);
        qDebug("GL: GL_MAX_TEXTURE_SIZE %d", (int)maxTex);

        static const char* vs =
            "attribute vec2 pos;\n"
            "uniform float angle;\n"
            "uniform vec2 offset;\n"
            "void main() {\n"
            "  float c = cos(angle), s = sin(angle);\n"
            "  vec2 p = vec2(pos.x * c - pos.y * s, pos.x * s + pos.y * c) * 0.5 + offset;\n"
            "  gl_Position = vec4(p, 0.0, 1.0);\n"
            "}\n";
        static const char* fs =
            "precision mediump float;\n"
            "uniform vec4 color;\n"
            "void main() { gl_FragColor = color; }\n";
        GLuint v = compile(GL_VERTEX_SHADER, vs);
        GLuint f = compile(GL_FRAGMENT_SHADER, fs);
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
                qDebug("GL: link failed: %s", info);
                glDeleteProgram(m_program);
                m_program = 0;
            } else {
                m_angleLoc = glGetUniformLocation(m_program, "angle");
                m_colorLoc = glGetUniformLocation(m_program, "color");
                m_offsetLoc = glGetUniformLocation(m_program, "offset");
                qDebug("GL: shader program ready");
            }
        }
        m_glReady = true;
    }

    void resizeGL(int w, int h) { qDebug("GL: resizeGL %dx%d", w, h); }
    void paintGL() {}

    bool event(QEvent* e)
    {
        const QEvent::Type t = e->type();
        const char* name = typeName(t);
        switch (t) {
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd: {
            ++m_touchEvents;
            QTouchEvent* te = static_cast<QTouchEvent*>(e);
            const QList<QTouchEvent::TouchPoint>& pts = te->touchPoints();
            for (int i = 0; i < pts.size(); ++i) {
                const QTouchEvent::TouchPoint& p = pts.at(i);
                qDebug("Input: %s point id %d state 0x%x pos %.1f,%.1f primary %d", name, p.id(),
                       (unsigned)p.state(), p.pos().x(), p.pos().y(), p.isPrimary() ? 1 : 0);
                if (p.state() & Qt::TouchPointPressed) vibrate();
            }
            m_fingers = (t == QEvent::TouchEnd) ? 0 : pts.size();
            e->accept();
            return true;
        }
        case QEvent::MouseButtonPress:
        case QEvent::MouseMove:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick: {
            ++m_mouseEvents;
            QMouseEvent* me = static_cast<QMouseEvent*>(e);
            qDebug("Input: %s pos %d,%d buttons 0x%x", name, me->x(), me->y(), (unsigned)me->buttons());
            if (t == QEvent::MouseButtonPress) { if (m_fingers == 0) m_fingers = 1; }
            else if (t == QEvent::MouseButtonRelease) m_fingers = 0;
            e->accept();
            return true;
        }
        case QEvent::KeyPress:
        case QEvent::KeyRelease: {
            QKeyEvent* ke = static_cast<QKeyEvent*>(e);
            qDebug("Input: %s key 0x%x scan %u virtual %u modifiers 0x%x repeat %d text '%s'", name,
                   ke->key(), ke->nativeScanCode(), ke->nativeVirtualKey(), (unsigned)ke->modifiers(),
                   ke->isAutoRepeat() ? 1 : 0, ke->text().toUtf8().constData());
            e->accept();
            return true;
        }
        case QEvent::Close:
            qDebug("Window: Close");
            m_quit = true;
            break;
        default:
            if (name) qDebug("Window: %s (active window %d)", name, isActiveWindow() ? 1 : 0);
            break;
        }
        return QGLWidget::event(e);
    }

private:
    GLuint compile(GLenum type, const char* src)
    {
        GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, 0);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char info[512];
            glGetShaderInfoLog(s, sizeof(info), 0, info);
            qDebug("GL: shader compile failed: %s", info);
            glDeleteShader(s);
            return 0;
        }
        return s;
    }

    void vibrate()
    {
        if (!m_haptics) return;
        m_haptics->stop();
        m_haptics->start();
        qDebug("Haptics: start, state %d", (int)m_haptics->state());
    }

    GLuint m_program;
    GLint m_angleLoc;
    QFeedbackHapticsEffect* m_haptics;
    bool m_quit;
    int m_touchEvents;
    int m_mouseEvents;
    bool m_glReady;
    GLint m_colorLoc;
    GLint m_offsetLoc;
    int m_fingers;
    float m_offsetX;
    float m_offsetY;
};

// ---------------------------------------------------------------------------

static void waitMs(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, SLOT(quit()));
    loop.exec();
}

int main(int argc, char** argv)
{
    g_clock.start();
    QApplication app(argc, argv);
    openLog();
    GlobalFilter filter;
    app.installEventFilter(&filter);
    qDebug("Spike: Qt runtime %s, compiled against %s", qVersion(), QT_VERSION_STR);
    QRect screen = QApplication::desktop()->screenGeometry();
    qDebug("Spike: screen %dx%d", screen.width(), screen.height());

    Monitor monitor;

    // Haptics
    QFeedbackHapticsEffect haptics;
    haptics.setDuration(50);
    haptics.setIntensity(1.0);
    QObject::connect(&haptics, SIGNAL(error(QFeedbackEffect::ErrorType)), &monitor,
                     SLOT(hapticsError(QFeedbackEffect::ErrorType)));

    // Accelerometer
    QAccelerometer accel;
    bool accelBackend = accel.connectToBackend();
    bool accelStarted = accel.start();
    qDebug("Tilt: backend %d, started %d, active %d, identifier %s", accelBackend ? 1 : 0,
           accelStarted ? 1 : 0, accel.isActive() ? 1 : 0, accel.identifier().constData());

    // Effects: 440 Hz sine through QAudioOutput in pull mode, 250 ms buffer.
    QAudioFormat fmt;
    fmt.setFrequency(44100);
    fmt.setChannels(2);
    fmt.setSampleSize(16);
    fmt.setCodec(QString::fromLatin1("audio/pcm"));
    fmt.setByteOrder(QAudioFormat::LittleEndian);
    fmt.setSampleType(QAudioFormat::SignedInt);
    QAudioDeviceInfo devInfo = QAudioDeviceInfo::defaultOutputDevice();
    qDebug("Audio: default device '%s', format supported %d", devInfo.deviceName().toUtf8().constData(),
           devInfo.isFormatSupported(fmt) ? 1 : 0);
    QAudioOutput audio(fmt);
    QObject::connect(&audio, SIGNAL(stateChanged(QAudio::State)), &monitor, SLOT(audioState(QAudio::State)));
    audio.setBufferSize(44100 * 4 / 4);
    SineDevice sine;
    sine.open(QIODevice::ReadOnly);
    audio.start(&sine);
    qDebug("Audio: asked buffer %d bytes, got %d, period %d, state %d, error %d", 44100 * 4 / 4,
           audio.bufferSize(), audio.periodSize(), (int)audio.state(), (int)audio.error());

    // Music: one MP3 through QMediaPlayer.
    QMediaPlayer player;
    QObject::connect(&player, SIGNAL(stateChanged(QMediaPlayer::State)), &monitor,
                     SLOT(mediaState(QMediaPlayer::State)));
    QObject::connect(&player, SIGNAL(mediaStatusChanged(QMediaPlayer::MediaStatus)), &monitor,
                     SLOT(mediaStatus(QMediaPlayer::MediaStatus)));
    QObject::connect(&player, SIGNAL(error(QMediaPlayer::Error)), &monitor, SLOT(mediaError(QMediaPlayer::Error)));
    QObject::connect(&player, SIGNAL(durationChanged(qint64)), &monitor, SLOT(mediaDuration(qint64)));
    QString mp3 = findMp3();
    if (mp3.isEmpty()) {
        qDebug("Music: no test.mp3 found in F:/Redbound, E:/Redbound or C:/Data/Redbound");
    } else {
        qDebug("Music: playing %s", mp3.toUtf8().constData());
        player.setMedia(QMediaContent(QUrl::fromLocalFile(mp3)));
        player.setVolume(60);
        player.play();
    }

    // GL widget
    SpikeWidget w;
    w.setHaptics(&haptics);
    w.showFullScreen();
    qDebug("Window: shown full screen, size %dx%d", w.width(), w.height());

    const long long targetMs = 60000;
    long long activeMs = 0;
    int drawn = 0;
    int loops = 0;
    bool wasActive = true;
    long long maxFrameMs = 0;
    QElapsedTimer frameTimer;
    QElapsedTimer runTimer;
    frameTimer.start();
    runTimer.start();

    while (activeMs < targetMs && !w.quitRequested()) {
        app.processEvents();
        ++loops;
        bool active = w.isActiveWindow() && w.isVisible();
        if (active != wasActive) {
            qDebug("Spike: %s at frame %d", active ? "active again" : "inactive", drawn);
            if (active) w.logContext("after return");
            wasActive = active;
        }
        if (!active || !w.glReady()) {
            waitMs(100);
            frameTimer.restart();
            continue;
        }

        QAccelerometerReading* tilt = accel.reading();
        if (tilt) w.setOffset((float)(tilt->x() / 20.0), (float)(tilt->y() / 20.0));
        w.drawFrame(drawn);
        ++drawn;

        long long ft = frameTimer.restart();
        activeMs += ft;
        if (ft > maxFrameMs) maxFrameMs = ft;
        if (ft > 100) qDebug("Spike: long frame %d: %lld ms", drawn, ft);

        if (drawn % 30 == 0) {
            QAccelerometerReading* r = accel.reading();
            if (r) qDebug("Tilt: frame %d x %.2f y %.2f z %.2f", drawn, r->x(), r->y(), r->z());
            else qDebug("Tilt: no reading");
            qDebug("Audio: frame %d, state %d, error %d, bytesFree %d, processed %lld ms, wall %lld ms, "
                   "reads %d, bytes %lld, max request %lld",
                   drawn, (int)audio.state(), (int)audio.error(), audio.bytesFree(),
                   (long long)(audio.processedUSecs() / 1000), (long long)runTimer.elapsed(),
                   sine.reads(), sine.bytes(), (long long)sine.maxRequest());
        }
    }

    qDebug("Spike: done, %d frames drawn in %d loops, %lld ms, max frame %lld ms, touch events %d, "
           "mouse events %d, filtered input events %d, quit requested %d",
           drawn, loops, (long long)runTimer.elapsed(), maxFrameMs, w.touchEvents(), w.mouseEvents(),
           filter.count(), w.quitRequested() ? 1 : 0);

    audio.stop();
    player.stop();
    accel.stop();
    if (g_log) {
        qInstallMsgHandler(0);
        fclose(g_log);
        g_log = 0;
    }
    return 0;
}

#include "main.moc"
