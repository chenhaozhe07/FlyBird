#include "audiomanager.h"

#include <QFile>
#include <QHash>
#include <QUrl>
#include <QDebug>

#if defined(QT_MULTIMEDIA_LIB)
#  include <QSoundEffect>
#  define FLYBIRD_HAS_MULTIMEDIA 1
#elif defined(__has_include)
#  if __has_include(<QSoundEffect>)
#    include <QSoundEffect>
#    define FLYBIRD_HAS_MULTIMEDIA 1
#  endif
#endif
#ifndef FLYBIRD_HAS_MULTIMEDIA
#  define FLYBIRD_HAS_MULTIMEDIA 0
#endif

class QSoundEffect;

struct AudioManager::Impl
{
    QHash<int, QObject*> effects;
    bool enabled = true;
    int  volume  = 70;
};

AudioManager::AudioManager(QObject* parent)
    : QObject(parent)
    , d(new Impl)
{
#if FLYBIRD_HAS_MULTIMEDIA
    struct Entry {
        Sfx         id;
        const char* path;
    };
    // 资源路径由周忠泽按此命名提供，并在 qrc.qrc 中以 prefix="/sounds" 登记。
    const Entry table[] = {
        { Sfx::Flap,  ":/sounds/wing.wav"  },
        { Sfx::Score, ":/sounds/point.wav" },
        { Sfx::Hit,   ":/sounds/hit.wav"   },
    };

    for (const Entry& entry : table) {
        const QString path = QString::fromLatin1(entry.path);
        if (!QFile::exists(path)) {
            qWarning() << "[AudioManager] 缺少音效资源，已跳过：" << path;
            continue;
        }
        auto* effect = new QSoundEffect(this);
        effect->setSource(QUrl(QStringLiteral("qrc") + path));
        effect->setVolume(d->volume / 100.0);
        d->effects.insert(static_cast<int>(entry.id), effect);
    }
#else
    qWarning() << "[AudioManager] 未启用 Qt Multimedia，音效将被静默忽略";
#endif
}

AudioManager::~AudioManager()
{
    stopAll();
    delete d;
    d = nullptr;
}

void AudioManager::setEnabled(bool enabled)
{
    d->enabled = enabled;
    if (!enabled) {
        stopAll();
    }
}

bool AudioManager::isEnabled() const
{
    return d->enabled;
}

void AudioManager::setVolume(int percent)
{
    d->volume = qBound(0, percent, 100);
#if FLYBIRD_HAS_MULTIMEDIA
    for (QObject* object : d->effects) {
        if (auto* effect = qobject_cast<QSoundEffect*>(object)) {
            effect->setVolume(d->volume / 100.0);   // QSoundEffect 的音量是 0.0 ~ 1.0
        }
    }
#endif
}

int AudioManager::volume() const
{
    return d->volume;
}

void AudioManager::play(Sfx sfx)
{
    if (!d->enabled || d->volume <= 0) {
        return;
    }
#if FLYBIRD_HAS_MULTIMEDIA
    auto* effect = qobject_cast<QSoundEffect*>(
                       d->effects.value(static_cast<int>(sfx), nullptr));
    if (!effect) {
        return;   // 资源缺失：静默降级
    }
    if (effect->status() == QSoundEffect::Error) {
        return;
    }
    effect->play();
#else
    Q_UNUSED(sfx)
#endif
}

void AudioManager::stopAll()
{
#if FLYBIRD_HAS_MULTIMEDIA
    for (QObject* object : d->effects) {
        if (auto* effect = qobject_cast<QSoundEffect*>(object)) {
            effect->stop();
        }
    }
#endif
}