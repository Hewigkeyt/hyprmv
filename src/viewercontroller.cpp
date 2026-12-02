#include "viewercontroller.h"
#include <QFutureWatcher>
#include <QtConcurrentRun>

#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QImageWriter>
#include <QMimeDatabase>
#include <QProcess>
#include <QTransform>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>
#include <QIcon>
#include <QUrl>

ViewerController::ViewerController(QObject *parent) : QObject(parent)
{
    QSettings settings;
    m_themeName = settings.value(QStringLiteral("appearance/theme"), QStringLiteral("Monokai Pro")).toString();
    m_windowOpacity = settings.value(QStringLiteral("appearance/opacity"), 1.0).toDouble();
    m_thumbnailsVisible = settings.value(QStringLiteral("appearance/thumbnailsVisible"), true).toBool();
    for (const QString &root : QIcon::themeSearchPaths()) {
        const QFileInfoList directories = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &directory : directories) {
            const QString name = directory.fileName();
            const QString lower = name.toLower();
            if (QFileInfo::exists(directory.absoluteFilePath() + QStringLiteral("/index.theme"))
                && name != QStringLiteral("hicolor") && name != QStringLiteral("default")
                && !lower.contains(QStringLiteral("cursor")))
                m_iconThemes.append(name);
        }
    }
    m_iconThemes.removeDuplicates();
    m_iconThemes.sort(Qt::CaseInsensitive);
    m_iconTheme = settings.value(QStringLiteral("appearance/iconTheme"), QIcon::themeName()).toString();
    if (!m_iconThemes.contains(m_iconTheme)) {
        if (m_iconThemes.contains(QStringLiteral("Papirus-Dark"))) m_iconTheme = QStringLiteral("Papirus-Dark");
        else if (m_iconThemes.contains(QStringLiteral("breeze-dark"))) m_iconTheme = QStringLiteral("breeze-dark");
        else if (m_iconThemes.contains(QStringLiteral("breeze"))) m_iconTheme = QStringLiteral("breeze");
        else if (!m_iconThemes.isEmpty()) m_iconTheme = m_iconThemes.first();
    }
    QIcon::setFallbackThemeName(m_iconThemes.contains(QStringLiteral("Papirus-Dark"))
        ? QStringLiteral("Papirus-Dark") : QStringLiteral("hicolor"));
    if (!m_iconTheme.isEmpty()) {
        QIcon::setThemeName(m_iconTheme);
        settings.setValue(QStringLiteral("appearance/iconTheme"), m_iconTheme);
    }
}

void ViewerController::setThemeName(const QString &name)
{
    if (name == m_themeName) return;
    m_themeName = name;
    QSettings().setValue(QStringLiteral("appearance/theme"), name);
    emit appearanceChanged();
}

void ViewerController::setWindowOpacity(double opacity)
{
    opacity = qBound(0.55, opacity, 1.0);
    if (qFuzzyCompare(opacity, m_windowOpacity)) return;
    m_windowOpacity = opacity;
    QSettings().setValue(QStringLiteral("appearance/opacity"), opacity);
    emit appearanceChanged();
}

void ViewerController::setIconTheme(const QString &name)
{
    if (name == m_iconTheme || !m_iconThemes.contains(name)) return;
    m_iconTheme = name;
    QIcon::setThemeName(name);
    QSettings().setValue(QStringLiteral("appearance/iconTheme"), name);
    emit appearanceChanged();
}

void ViewerController::setThumbnailsVisible(bool visible)
{
    if (visible == m_thumbnailsVisible) return;
    m_thumbnailsVisible = visible;
    QSettings().setValue(QStringLiteral("appearance/thumbnailsVisible"), visible);
    emit appearanceChanged();
}

bool ViewerController::isImage(const QString &path)
{
    QMimeDatabase db;
    return db.mimeTypeForFile(path, QMimeDatabase::MatchExtension).name().startsWith("image/");
}

QString ViewerController::currentPath() const
{
    return hasImage() ? m_files.at(m_index) : QString();
}

QString ViewerController::currentUrl() const
{
    if (!hasImage()) return {};
    const QString path = m_dirty && !m_previewPath.isEmpty() ? m_previewPath : currentPath();
    return QUrl::fromLocalFile(path).toString() + QStringLiteral("?v=%1").arg(m_previewRevision);
}

int ViewerController::imageWidth() const
{
    if (!m_workingImage.isNull()) return m_workingImage.width();
    return hasImage() ? QImageReader(currentPath()).size().width() : 0;
}

int ViewerController::imageHeight() const
{
    if (!m_workingImage.isNull()) return m_workingImage.height();
    return hasImage() ? QImageReader(currentPath()).size().height() : 0;
}

QString ViewerController::displayName() const
{
    return hasImage() ? QFileInfo(currentPath()).fileName() : QStringLiteral("HyprMV");
}

QString ViewerController::statusText() const
{
    if (!hasImage()) return QStringLiteral("No image open");
    QImageReader reader(currentPath());
    const QSize size = !m_workingImage.isNull() ? m_workingImage.size() : reader.size();
    const qint64 bytes = QFileInfo(currentPath()).size();
    const QString dimensions = size.isValid()
        ? QStringLiteral("%1 × %2").arg(size.width()).arg(size.height()) : QStringLiteral("Unknown size");
    return QStringLiteral("%1  ·  %2  ·  %3 of %4")
        .arg(dimensions, QLocale().formattedDataSize(bytes))
        .arg(m_index + 1).arg(m_files.size());
}

static QVariantList readMetadata(const QString &path, const QSize &editedSize)
{
    QVariantList rows;
    const QFileInfo info(path);
    QImageReader reader(path);
    const QSize size = editedSize.isValid() ? editedSize : reader.size();
    auto add = [&rows](const QString &label, const QString &value) {
        rows.append(QVariantMap{{"label", label}, {"value", value}});
    };
    add(QStringLiteral("Name"), info.fileName());
    add(QStringLiteral("Folder"), info.absolutePath());
    add(QStringLiteral("Type"), QString::fromLatin1(reader.format()).toUpper());
    if (size.isValid()) add(QStringLiteral("Dimensions"), QStringLiteral("%1 × %2 px").arg(size.width()).arg(size.height()));
    add(QStringLiteral("File size"), QLocale().formattedDataSize(info.size()));
    add(QStringLiteral("Modified"), QLocale().toString(info.lastModified(), QLocale::ShortFormat));
    for (const QString &key : reader.textKeys())
        add(key, reader.text(key));
    const QString exiftool = QStandardPaths::findExecutable(QStringLiteral("exiftool"));
    if (!exiftool.isEmpty()) {
        QProcess process;
        process.start(exiftool, {QStringLiteral("-j"), QStringLiteral("-G1"),
            QStringLiteral("-a"), QStringLiteral("-s"), path});
        if (process.waitForFinished(3000)) {
            const QJsonArray result = QJsonDocument::fromJson(process.readAllStandardOutput()).array();
            if (!result.isEmpty()) {
                const QJsonObject object = result.first().toObject();
                static const QStringList hidden = {
                    QStringLiteral("SourceFile"), QStringLiteral("File:FileName"),
                    QStringLiteral("File:Directory"), QStringLiteral("File:FileSize"),
                    QStringLiteral("File:FileModifyDate"), QStringLiteral("File:FileType"),
                    QStringLiteral("File:ImageWidth"), QStringLiteral("File:ImageHeight")};
                for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
                    if (hidden.contains(it.key()) || it.value().isObject() || it.value().isArray()) continue;
                    const QString value = it.value().toVariant().toString();
                    if (!value.isEmpty()) add(it.key(), value);
                }
            }
        }
    }
    return rows;
}

void ViewerController::requestMetadata()
{
    const auto request = ++m_metadataRequest;
    m_metadata.clear();
    emit metadataChanged();
    const auto path = currentPath();
    if (path.isEmpty()) return;
    const auto size = m_workingImage.size();
    auto *watcher = new QFutureWatcher<QVariantList>(this);
    connect(watcher, &QFutureWatcher<QVariantList>::finished, this, [this, watcher, request, path] {
        if (request == m_metadataRequest && path == currentPath()) {
            m_metadata = watcher->result();
            emit metadataChanged();
        }
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([path, size] { return readMetadata(path, size); }));
}

void ViewerController::loadDirectory(const QString &path, const QString &preferred)
{
    emit imageCollectionOpening();
    ++m_previewRevision;
    const auto request = ++m_directoryRequest;
    if (!preferred.isEmpty()) {
        m_files = {preferred};
        m_index = 0;
        m_browsePath = path;
        m_browseMode = false;
        m_workingImage = {};
        m_undo.clear();
        m_redo.clear();
        m_dirty = false;
        resetTransform();
        emit filesChanged();
        emit currentChanged();
        emit editStateChanged();
        emit browseChanged();

        auto *watcher = new QFutureWatcher<QStringList>(this);
        connect(watcher, &QFutureWatcher<QStringList>::finished, this, [this, watcher, request, preferred] {
            const auto siblings = watcher->result();
            watcher->deleteLater();
            if (request != m_directoryRequest || currentPath() != preferred)
                return;
            const auto index = siblings.indexOf(preferred);
            if (index < 0)
                return;
            m_files = siblings;
            m_index = index;
            emit filesChanged();
            emit currentChanged();
        });
        watcher->setFuture(QtConcurrent::run([path] {
            QStringList siblings;
            const auto entries = QDir(path).entryList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
            const QDir directory(path);
            for (const auto &name : entries) {
                if (isImage(name))
                    siblings.append(directory.absoluteFilePath(name));
            }
            return siblings;
        }));
        return;
    }
    QDir dir(path);
    const QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
    QStringList result;
    for (const QFileInfo &entry : entries)
        if (isImage(entry.absoluteFilePath())) result << entry.absoluteFilePath();
    m_files = result;
    m_browsePath = dir.absolutePath();
    m_index = m_files.isEmpty() ? -1 : 0;
    m_browseMode = false;
    m_workingImage = {}; m_undo.clear(); m_redo.clear(); m_dirty = false;
    resetTransform();
    emit filesChanged();
    emit currentChanged();
    emit browseChanged();
}

void ViewerController::openBrowse(const QString &requestedPath)
{
    QString path = requestedPath;
    if (path.startsWith(QStringLiteral("file:"))) path = QUrl(path).toLocalFile();
    if (path.isEmpty()) {
        path = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if (path.isEmpty() || !QFileInfo(path).isDir()) path = QDir::homePath();
    }
    const QFileInfo target(path);
    if (!target.isDir() || !target.isReadable()) {
        emit error(QStringLiteral("Cannot browse folder: %1").arg(path));
        return;
    }
    QDir directory(target.absoluteFilePath());
    const QFileInfoList entries = directory.entryInfoList(
        QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Readable,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    QVariantList visible;
    bool hasImages = false;
    for (const QFileInfo &entry : entries) {
        if (!entry.isDir() && !isImage(entry.absoluteFilePath())) continue;
        if (!entry.isDir()) hasImages = true;
        visible.append(QVariantMap{
            {QStringLiteral("name"), entry.fileName()},
            {QStringLiteral("path"), entry.absoluteFilePath()},
            {QStringLiteral("url"), entry.isDir() ? QString() : QUrl::fromLocalFile(entry.absoluteFilePath()).toString()},
            {QStringLiteral("isDir"), entry.isDir()}});
    }
    m_browsePath = directory.absolutePath();
    m_browseEntries = visible;
    m_browseHasImages = hasImages;
    m_browseMode = true;
    ++m_directoryRequest;
    emit browseChanged();
}

void ViewerController::browseUp()
{
    if (!m_browseMode) return;
    QDir directory(m_browsePath);
    if (directory.cdUp()) openBrowse(directory.absolutePath());
}

void ViewerController::activateBrowseEntry(int index)
{
    if (index < 0 || index >= m_browseEntries.size()) return;
    const QVariantMap entry = m_browseEntries.at(index).toMap();
    if (entry.value(QStringLiteral("isDir")).toBool()) openBrowse(entry.value(QStringLiteral("path")).toString());
    else open(entry.value(QStringLiteral("path")).toString());
}

void ViewerController::viewBrowseFolder()
{
    if (!m_browseMode || !m_browseHasImages) return;
    for (const QVariant &value : std::as_const(m_browseEntries)) {
        const QVariantMap entry = value.toMap();
        if (!entry.value(QStringLiteral("isDir")).toBool()) {
            open(entry.value(QStringLiteral("path")).toString());
            return;
        }
    }
}

void ViewerController::returnToBrowse()
{
    if (m_browseMode) return;
    const QString folder = hasImage() ? QFileInfo(currentPath()).absolutePath() : m_browsePath;
    openBrowse(folder);
}

void ViewerController::open(const QString &value)
{
    const QString path = value.startsWith("file:") ? QUrl(value).toLocalFile() : value;
    QFileInfo info(path);
    if (info.isDir()) { loadDirectory(info.absoluteFilePath()); return; }
    if (!info.exists() || !isImage(info.absoluteFilePath())) {
        emit error(QStringLiteral("Not a readable image: %1").arg(path));
        return;
    }
    loadDirectory(info.absolutePath(), info.absoluteFilePath());
}

void ViewerController::openMany(const QStringList &paths)
{
    QStringList result;
    for (const QString &value : paths) {
        const QString path = value.startsWith("file:") ? QUrl(value).toLocalFile() : value;
        if (QFileInfo(path).isFile() && isImage(path)) result << QFileInfo(path).absoluteFilePath();
    }
    result.removeDuplicates();
    if (result.isEmpty()) return;
    emit imageCollectionOpening();
    ++m_previewRevision;
    ++m_directoryRequest;
    m_files = result;
    m_index = 0;
    m_browseMode = false;
    m_workingImage = {}; m_undo.clear(); m_redo.clear(); m_dirty = false;
    resetTransform();
    emit filesChanged();
    emit currentChanged();
    emit editStateChanged();
    emit browseChanged();
}

void ViewerController::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_files.size() || index == m_index) return;
    m_index = index;
    m_workingImage = {}; m_undo.clear(); m_redo.clear(); m_dirty = false;
    resetTransform();
    emit editStateChanged();
    emit currentChanged();
}

void ViewerController::next() { if (!m_files.isEmpty()) setCurrentIndex((m_index + 1) % m_files.size()); }
void ViewerController::previous() { if (!m_files.isEmpty()) setCurrentIndex((m_index - 1 + m_files.size()) % m_files.size()); }
void ViewerController::rotateLeft() { m_rotation = (m_rotation + 270) % 360; emit transformChanged(); }
void ViewerController::rotateRight() { m_rotation = (m_rotation + 90) % 360; emit transformChanged(); }
void ViewerController::mirror() { m_mirrored = !m_mirrored; emit transformChanged(); }
void ViewerController::resetTransform() { m_rotation = 0; m_mirrored = false; emit transformChanged(); }

bool ViewerController::ensureWorkingImage()
{
    if (!m_workingImage.isNull()) return true;
    if (!hasImage()) return false;
    QImageReader reader(currentPath());
    reader.setAutoTransform(true);
    m_workingImage = reader.read();
    m_originalImageKey = m_workingImage.cacheKey();
    if (m_workingImage.isNull()) {
        emit error(reader.errorString());
        return false;
    }
    return true;
}

void ViewerController::pushEdit(const QImage &image)
{
    if (!ensureWorkingImage() || image.isNull()) return;
    m_undo.append(m_workingImage);
    if (m_undo.size() > 12) m_undo.removeFirst();
    m_redo.clear();
    m_workingImage = image;
    m_dirty = true;
    updatePreview();
}

void ViewerController::updatePreview()
{
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(cache);
    m_previewPath = cache + QStringLiteral("/edit-preview-%1.png").arg(QCoreApplication::applicationPid());
    m_workingImage.save(m_previewPath, "PNG");
    ++m_previewRevision;
    emit editStateChanged();
    emit currentChanged();
}

bool ViewerController::crop(int x, int y, int width, int height)
{
    if (!ensureWorkingImage()) return false;
    const QRect requested(x, y, width, height);
    const QRect valid = requested.intersected(m_workingImage.rect());
    if (valid.width() < 1 || valid.height() < 1) { emit error(QStringLiteral("Crop area is outside the image")); return false; }
    pushEdit(m_workingImage.copy(valid));
    return true;
}

bool ViewerController::resizeImage(int width, int height)
{
    if (!ensureWorkingImage() || width < 1 || height < 1 || width > 50000 || height > 50000) {
        emit error(QStringLiteral("Invalid output dimensions"));
        return false;
    }
    pushEdit(m_workingImage.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    return true;
}

bool ViewerController::adjust(int brightness, int contrast, int saturation)
{
    if (!ensureWorkingImage()) return false;
    QImage output = m_workingImage.convertToFormat(QImage::Format_ARGB32);
    const double contrastFactor = qBound(0.0, (100.0 + contrast) / 100.0, 2.0);
    const double saturationFactor = qBound(0.0, (100.0 + saturation) / 100.0, 2.0);
    const int brightnessOffset = qBound(-100, brightness, 100) * 255 / 100;
    for (int y = 0; y < output.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(output.scanLine(y));
        for (int x = 0; x < output.width(); ++x) {
            QColor color = QColor::fromRgba(line[x]);
            int r = qBound(0, int((color.red() - 128) * contrastFactor + 128) + brightnessOffset, 255);
            int g = qBound(0, int((color.green() - 128) * contrastFactor + 128) + brightnessOffset, 255);
            int b = qBound(0, int((color.blue() - 128) * contrastFactor + 128) + brightnessOffset, 255);
            const int gray = qRound(0.2126 * r + 0.7152 * g + 0.0722 * b);
            r = qBound(0, qRound(gray + (r - gray) * saturationFactor), 255);
            g = qBound(0, qRound(gray + (g - gray) * saturationFactor), 255);
            b = qBound(0, qRound(gray + (b - gray) * saturationFactor), 255);
            line[x] = qRgba(r, g, b, color.alpha());
        }
    }
    pushEdit(output);
    return true;
}

void ViewerController::undo()
{
    if (m_undo.isEmpty() || !ensureWorkingImage()) return;
    m_redo.append(m_workingImage);
    m_workingImage = m_undo.takeLast();
    m_dirty = m_workingImage.cacheKey() != m_originalImageKey;
    if (m_dirty) updatePreview();
    else { ++m_previewRevision; emit editStateChanged(); emit currentChanged(); }
}

void ViewerController::redo()
{
    if (m_redo.isEmpty() || !ensureWorkingImage()) return;
    m_undo.append(m_workingImage);
    m_workingImage = m_redo.takeLast();
    m_dirty = true;
    updatePreview();
}

void ViewerController::discardEdits()
{
    m_workingImage = {};
    m_undo.clear();
    m_redo.clear();
    m_dirty = false;
    resetTransform();
    ++m_previewRevision;
    emit editStateChanged();
    emit currentChanged();
}

bool ViewerController::saveAs(const QString &value)
{
    if (!hasImage()) return false;
    QString destination = value.startsWith("file:") ? QUrl(value).toLocalFile() : value;
    return writeImage(destination, QFileInfo(destination).absoluteFilePath() == QFileInfo(currentPath()).absoluteFilePath());
}

bool ViewerController::saveOverwrite()
{
    return hasImage() && writeImage(currentPath(), true);
}

bool ViewerController::writeImage(const QString &destination, bool atomicReplace)
{
    if (!ensureWorkingImage()) return false;
    QImage image = m_workingImage;
    QTransform transform;
    if (m_mirrored) transform.scale(-1, 1);
    transform.rotate(m_rotation);
    image = image.transformed(transform, Qt::SmoothTransformation);
    const QFileInfo targetInfo(destination);
    QTemporaryFile temporary(targetInfo.absolutePath() + QStringLiteral("/.hyprmv-XXXXXX.%1").arg(targetInfo.suffix().isEmpty() ? QStringLiteral("png") : targetInfo.suffix()));
    temporary.setAutoRemove(true);
    if (!temporary.open()) { emit error(temporary.errorString()); return false; }
    const QString temporaryPath = temporary.fileName();
    temporary.close();
    QImageWriter writer(temporaryPath);
    writer.setQuality(95);
    if (!writer.write(image)) { emit error(writer.errorString()); return false; }
    const auto exiftool = QStandardPaths::findExecutable(QStringLiteral("exiftool"));
    if (!exiftool.isEmpty()) {
        QProcess metadata;
        metadata.start(exiftool, {"-TagsFromFile", currentPath(), "-all:all",
            "--Orientation", "--ImageWidth", "--ImageHeight", "--ExifImageWidth",
            "--ExifImageHeight", "--PixelXDimension", "--PixelYDimension",
            "--ThumbnailImage", "--PreviewImage", "-overwrite_original", temporaryPath});
        if (!metadata.waitForFinished(15000) || metadata.exitStatus() != QProcess::NormalExit
            || metadata.exitCode() != 0) {
            emit error(QStringLiteral("Could not copy image metadata. The destination was left untouched. %1")
                .arg(QString::fromLocal8Bit(metadata.readAllStandardError()).trimmed()));
            return false;
        }
    }
    QSaveFile output(destination);
    QFile input(temporaryPath);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
        emit error(QStringLiteral("Could not open save files for %1").arg(destination));
        return false;
    }
    const auto encoded = input.readAll();
    if (input.error() != QFileDevice::NoError || encoded.isEmpty()
        || output.write(encoded) != encoded.size() || !output.commit()) {
        emit error(QStringLiteral("Could not atomically save %1").arg(destination));
        return false;
    }
    if (atomicReplace)
        discardEdits();
    else
        open(destination);
    return true;
}

bool ViewerController::copyImage()
{
    if (!hasImage()) return false;
    if (!ensureWorkingImage()) return false;
    QImage image = m_workingImage;
    QTransform transform;
    if (m_mirrored) transform.scale(-1, 1);
    transform.rotate(m_rotation);
    QGuiApplication::clipboard()->setImage(image.transformed(transform, Qt::SmoothTransformation));
    return true;
}

bool ViewerController::moveToTrash()
{
    if (!hasImage()) return false;
    const int old = m_index;
    const QString path = currentPath();
    if (!QFile::moveToTrash(path)) { emit error(QStringLiteral("Could not move image to Trash")); return false; }
    m_files.removeAt(old);
    m_index = m_files.isEmpty() ? -1 : qMin(old, m_files.size() - 1);
    resetTransform();
    emit filesChanged();
    emit currentChanged();
    return true;
}

void ViewerController::revealInHyprfm()
{
    if (hasImage()) QProcess::startDetached(QStringLiteral("hyprfm"), {QFileInfo(currentPath()).absolutePath()});
}

QString ViewerController::thumbnailUrl(int index) const
{
    return index >= 0 && index < m_files.size() ? QUrl::fromLocalFile(m_files.at(index)).toString() : QString();
}

