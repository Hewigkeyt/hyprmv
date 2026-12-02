#include "viewercontroller.h"
#include <QCollator>
#include <algorithm>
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

static QFileInfoList naturallySortedEntries(const QDir &directory, QDir::Filters filters)
{
    auto entries = directory.entryInfoList(filters, QDir::Unsorted);
    const QLocale locale;
    QCollator collator(locale.language() == QLocale::C ? QLocale(QLocale::English) : locale);
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(entries.begin(), entries.end(), [&collator](const QFileInfo &a, const QFileInfo &b) {
        if (a.isDir() != b.isDir()) return a.isDir();
        const int order = collator.compare(a.fileName(), b.fileName());
        return order == 0 ? a.fileName() < b.fileName() : order < 0;
    });
    return entries;
}

void ViewerController::loadDirectory(const QString &path, const QString &preferred)
{
    emit imageCollectionOpening();
    ++m_previewRevision;
    const auto request = ++m_directoryRequest;
    if (!preferred.isEmpty()) {
        m_files = {preferred};
        m_index = 0;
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
            const auto entries = naturallySortedEntries(QDir(path), QDir::Files | QDir::Readable);
            for (const auto &entry : entries) {
                if (isImage(entry.fileName()))
                    siblings.append(entry.absoluteFilePath());
            }
            return siblings;
        }));
        return;
    }
    QDir dir(path);
    const auto entries = naturallySortedEntries(dir, QDir::Files | QDir::Readable);
    QStringList result;
    for (const QFileInfo &entry : entries)
        if (isImage(entry.absoluteFilePath())) result << entry.absoluteFilePath();
    m_files = result;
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
    const auto folder = target.absoluteFilePath();
    const auto modified = target.lastModified();
    if (folder == m_browsePath && !m_browseLoading && modified.isValid() && modified == m_browseModified) {
        m_browseMode = true;
        ++m_directoryRequest;
        emit browseChanged();
        return;
    }
    m_browsePath = folder;
    m_browseEntries.clear();
    m_browseHasImages = false;
    m_browseMode = true;
    m_browseLoading = true;
    const auto request = ++m_directoryRequest;
    emit browseChanged();
    emit browseEntriesChanged();
    using BrowseResult = std::pair<QVariantList, bool>;
    auto *watcher = new QFutureWatcher<BrowseResult>(this);
    connect(watcher, &QFutureWatcher<BrowseResult>::finished, this, [this, watcher, request, modified] {
        watcher->deleteLater();
        if (request != m_directoryRequest || !m_browseMode) return;
        const auto result = watcher->result();
        m_browseEntries = result.first;
        m_browseHasImages = result.second;
        m_browseLoading = false;
        m_browseModified = modified;
        emit browseEntriesChanged();
        emit browseChanged();
    });
    watcher->setFuture(QtConcurrent::run([directory = QDir(m_browsePath)] {
        const auto entries = naturallySortedEntries(directory,
            QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Readable);
        BrowseResult result{};
        for (const auto &entry : entries) {
            const bool folder = entry.isDir();
            if (!folder && !isImage(entry.fileName())) continue;
            result.second |= !folder;
            result.first.append(QVariantMap{
                {QStringLiteral("name"), entry.fileName()},
                {QStringLiteral("path"), entry.absoluteFilePath()},
                {QStringLiteral("url"), folder ? QString() : QUrl::fromLocalFile(entry.absoluteFilePath()).toString()},
                {QStringLiteral("isDir"), folder}});
        }
        return result;
    }));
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
    else openBrowseImage(entry.value(QStringLiteral("path")).toString());
}

void ViewerController::openBrowseImage(const QString &path)
{
    if (!m_browseMode || !m_browseHasImages) return;
    QStringList files;
    for (const QVariant &value : std::as_const(m_browseEntries)) {
        const QVariantMap entry = value.toMap();
        if (!entry.value(QStringLiteral("isDir")).toBool())
            files.append(entry.value(QStringLiteral("path")).toString());
    }
    const QString preferred = path.isEmpty() ? currentPath() : path;
    auto index = files.indexOf(preferred);
    if (index < 0) index = 0;
    const bool sameImage = currentPath() == files.at(index);
    const bool collectionChanged = m_files != files;
    if (collectionChanged && !sameImage) emit imageCollectionOpening();
    m_browseMode = false;
    if (collectionChanged) {
        m_files = files;
        m_index = -1;
        if (sameImage) m_index = index;
        emit filesChanged();
    }
    if (!sameImage) setCurrentIndex(index);
    else emit currentChanged();
    emit browseChanged();
}

void ViewerController::viewBrowseFolder()
{
    openBrowseImage({});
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

bool ViewerController::pushEdit(const QImage &image)
{
    if (!writePreview(image)) return false;
    m_undo.append(m_workingImage);
    if (m_undo.size() > 12) m_undo.removeFirst();
    m_redo.clear();
    m_workingImage = image;
    m_dirty = true;
    notifyEditChanged();
    return true;
}

bool ViewerController::writePreview(const QImage &image)
{
    if (image.isNull()) {
        emit error(QStringLiteral("Could not allocate the edited image."));
        return false;
    }
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    const QString path = cache + QStringLiteral("/edit-preview-%1.png").arg(QCoreApplication::applicationPid());
    QSaveFile preview(path);
    if (cache.isEmpty() || !QDir().mkpath(cache) || !preview.open(QIODevice::WriteOnly)
        || !image.save(&preview, "PNG") || !preview.commit()) {
        emit error(QStringLiteral("Could not write the edit preview. The current edit was left intact."));
        return false;
    }
    m_previewPath = path;
    return true;
}

void ViewerController::notifyEditChanged()
{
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
    return pushEdit(m_workingImage.copy(valid));
}

bool ViewerController::resizeImage(int width, int height)
{
    constexpr qint64 maxPixels = 64'000'000;
    if (width < 1 || height < 1 || width > 50000 || height > 50000
        || qint64(width) * height > maxPixels) {
        emit error(QStringLiteral("Resize requires positive dimensions and an output of at most 64 megapixels."));
        return false;
    }
    if (!ensureWorkingImage()) return false;
    return pushEdit(m_workingImage.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}

static QImage adjustedImage(const QImage &image, int brightness, int contrast, int saturation)
{
    QImage output = image.convertToFormat(QImage::Format_ARGB32);
    if (output.isNull()) return {};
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
    return output;
}

QString ViewerController::colorPreview(int brightness, int contrast, int saturation)
{
    if (!ensureWorkingImage()) return {};
    if (m_colorPreviewKey != m_workingImage.cacheKey()) {
        m_colorPreviewKey = m_workingImage.cacheKey();
        m_colorPreviewBase = m_workingImage.scaled(QSize(640, 640), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    m_colorPreview = adjustedImage(m_colorPreviewBase, brightness, contrast, saturation);
    if (m_colorPreview.isNull()) return {};
    return QStringLiteral("image://color-preview/%1").arg(++m_colorPreviewRevision);
}

QImage ViewerController::colorPreviewImage(const QString &id) const
{
    return id == QString::number(m_colorPreviewRevision) ? m_colorPreview : QImage();
}

bool ViewerController::adjust(int brightness, int contrast, int saturation)
{
    if (!ensureWorkingImage()) return false;
    return pushEdit(adjustedImage(m_workingImage, brightness, contrast, saturation));
}

void ViewerController::undo()
{
    if (m_undo.isEmpty() || !ensureWorkingImage()) return;
    const bool dirty = m_undo.constLast().cacheKey() != m_originalImageKey;
    if (dirty && !writePreview(m_undo.constLast())) return;
    m_redo.append(m_workingImage);
    m_workingImage = m_undo.takeLast();
    m_dirty = dirty;
    notifyEditChanged();
}

void ViewerController::redo()
{
    if (m_redo.isEmpty() || !ensureWorkingImage()) return;
    if (!writePreview(m_redo.constLast())) return;
    m_undo.append(m_workingImage);
    m_workingImage = m_redo.takeLast();
    m_dirty = true;
    notifyEditChanged();
}

void ViewerController::discardEdits()
{
    m_workingImage = {};
    m_undo.clear();
    m_redo.clear();
    m_dirty = false;
    resetTransform();
    notifyEditChanged();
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

static QString saveImageFile(const QString &source, const QString &destination,
                             QImage image, bool mirrored, int rotation)
{
    if (image.isNull()) {
        QImageReader reader(source);
        reader.setAutoTransform(true);
        image = reader.read();
        if (image.isNull()) return reader.errorString();
    }
    QTransform transform;
    if (mirrored) transform.scale(-1, 1);
    transform.rotate(rotation);
    image = image.transformed(transform, Qt::SmoothTransformation);
    const QFileInfo targetInfo(destination);
    QTemporaryFile temporary(targetInfo.absolutePath() + QStringLiteral("/.hyprmv-XXXXXX.%1").arg(targetInfo.suffix().isEmpty() ? QStringLiteral("png") : targetInfo.suffix()));
    temporary.setAutoRemove(true);
    if (!temporary.open()) return temporary.errorString();
    const QString temporaryPath = temporary.fileName();
    temporary.close();
    QImageWriter writer(temporaryPath);
    writer.setQuality(95);
    if (!writer.write(image)) return writer.errorString();
    const auto exiftool = QStandardPaths::findExecutable(QStringLiteral("exiftool"));
    if (!exiftool.isEmpty()) {
        QProcess metadata;
        metadata.start(exiftool, {"-TagsFromFile", source, "-all:all",
            "--Orientation", "--ImageWidth", "--ImageHeight", "--ExifImageWidth",
            "--ExifImageHeight", "--PixelXDimension", "--PixelYDimension",
            "--ThumbnailImage", "--PreviewImage", "-overwrite_original", temporaryPath});
        if (!metadata.waitForFinished(15000) || metadata.exitStatus() != QProcess::NormalExit
            || metadata.exitCode() != 0) {
            return QStringLiteral("Could not copy image metadata. %1")
                .arg(QString::fromLocal8Bit(metadata.readAllStandardError()).trimmed());
        }
    }
    QSaveFile output(destination);
    QFile input(temporaryPath);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly))
        return QStringLiteral("Could not open save files for %1").arg(destination);
    QByteArray chunk(256 * 1024, Qt::Uninitialized);
    while (!input.atEnd()) {
        const auto count = input.read(chunk.data(), chunk.size());
        if (count <= 0 || output.write(chunk.constData(), count) != count)
            return QStringLiteral("Could not write %1").arg(destination);
    }
    if (!output.commit()) return output.errorString();
    return {};
}

bool ViewerController::writeImage(const QString &destination, bool atomicReplace)
{
    if (m_saving || destination.isEmpty()) return false;
    if (QFileInfo(destination).suffix().compare(QStringLiteral("gif"), Qt::CaseInsensitive) == 0) {
        emit error(QStringLiteral("GIF editing exports a still image. Use Save a copy and choose PNG, JPEG, or WebP."));
        return false;
    }
    const auto source = currentPath();
    auto *watcher = new QFutureWatcher<QString>(this);
    connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, destination, atomicReplace] {
        const auto failure = watcher->result();
        watcher->deleteLater();
        if (failure.isEmpty()) {
            if (atomicReplace) discardEdits();
            else open(destination);
        }
        m_saving = false;
        emit savingChanged();
        if (!failure.isEmpty()) emit error(failure);
        emit saveFinished(failure.isEmpty());
    });
    m_saving = true;
    emit savingChanged();
    watcher->setFuture(QtConcurrent::run([source, destination, image = m_workingImage,
                                          mirrored = m_mirrored, rotation = m_rotation] {
        return saveImageFile(source, destination, image, mirrored, rotation);
    }));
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
    ++m_directoryRequest;
    m_files.removeAt(old);
    m_index = m_files.isEmpty() ? -1 : qMin(old, m_files.size() - 1);
    emit filesChanged();
    discardEdits();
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

QString ViewerController::nextPreloadUrl() const
{
    if (!hasImage() || m_files.size() < 2 || m_browseMode || m_dirty) return {};
    const auto &path = m_files.at((m_index + 1) % m_files.size());
    const auto format = QFileInfo(path).suffix().toLower();
    if (format != "jpg" && format != "jpeg" && format != "png" && format != "webp") return {};
    const auto size = QImageReader(path).size();
    if (!size.isValid() || qint64(size.width()) * size.height() > 12'000'000) return {};
    return QUrl::fromLocalFile(path).toString() + QStringLiteral("?v=%1").arg(m_previewRevision);
}

