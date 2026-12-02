#include "viewercontroller.h"

#include <QDir>
#include <QFile>
#include <QEventLoop>
#include <QTimer>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QTemporaryDir fixture;
    if (!fixture.isValid()) return 1;
    qputenv("XDG_CACHE_HOME", fixture.filePath("cache").toUtf8());
    qputenv("XDG_DATA_HOME", fixture.filePath("data").toUtf8());
    QGuiApplication app(argc, argv);
    app.setApplicationName("hyprmv-edit-test");
    const auto first = fixture.filePath("a.png");
    const auto second = fixture.filePath("b.png");
    QImage red(40, 30, QImage::Format_RGB32);
    red.fill(Qt::red);
    QImage blue(20, 10, QImage::Format_RGB32);
    blue.fill(Qt::blue);
    if (!red.save(first) || !blue.save(second)) return 2;

    ViewerController viewer;
    viewer.openMany({first, second});
    const auto previewUrl = viewer.colorPreview(0, 0, -100);
    const auto preview = viewer.colorPreviewImage(previewUrl.section('/', -1));
    if (preview.isNull() || preview.pixelColor(0, 0) != QColor(54, 54, 54) || viewer.dirty()) return 17;
    if (viewer.resizeImage(50000, 50000) || viewer.dirty()) return 3;
    if (!viewer.crop(0, 0, 10, 10) || !viewer.dirty() || !viewer.canUndo()) return 4;
    viewer.undo();
    if (viewer.dirty() || !viewer.canRedo()) return 5;

    const auto cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (!QDir(fixture.filePath("cache")).rename("hyprmv-edit-test", "saved-cache")) return 6;
    QFile blocker(cache);
    if (!blocker.open(QIODevice::WriteOnly)) return 7;
    blocker.close();
    viewer.redo();
    if (viewer.dirty() || !viewer.canRedo()) return 8;
    if (viewer.resizeImage(12, 12) || viewer.dirty() || viewer.canUndo()) return 9;
    if (!blocker.remove() || !QDir(fixture.filePath("cache")).rename("saved-cache", "hyprmv-edit-test")) return 10;

    viewer.redo();
    if (!viewer.dirty()) return 11;
    if (!QDir().mkpath(fixture.filePath("data")) || !viewer.moveToTrash()) return 12;
    if (viewer.currentPath() != second || viewer.dirty() || viewer.canUndo()
        || viewer.canRedo() || viewer.imageWidth() != 20 || viewer.imageHeight() != 10)
        return 13;

    viewer.rotateRight();
    if (!viewer.crop(2, 1, 8, 4)) return 14;
    const auto output = fixture.filePath("rotated-crop.png");
    QEventLoop saveLoop;
    bool savedSuccessfully = false;
    QObject::connect(&viewer, &ViewerController::saveFinished, &saveLoop, [&](bool success) {
        savedSuccessfully = success;
        saveLoop.quit();
    });
    QTimer::singleShot(20000, &saveLoop, &QEventLoop::quit);
    if (!viewer.saveAs(output) || !viewer.saving() || viewer.saveAs(output)) return 15;
    saveLoop.exec();
    if (!savedSuccessfully || viewer.saving()) return 18;
    const QImage saved(output);
    if (saved.size() != QSize(4, 8) || saved.pixelColor(0, 0) != QColor(Qt::blue)) return 16;
    QEventLoop browseLoop;
    QObject::connect(&viewer, &ViewerController::browseEntriesChanged, &browseLoop, [&] {
        if (!viewer.browseLoading()) browseLoop.quit();
    });
    viewer.returnToBrowse();
    QTimer::singleShot(5000, &browseLoop, &QEventLoop::quit);
    if (viewer.browseLoading()) browseLoop.exec();
    if (viewer.browseLoading() || !viewer.browseHasImages()) return 19;
    viewer.viewBrowseFolder();
    const auto selectedUrl = viewer.currentUrl();
    viewer.returnToBrowse();
    if (viewer.browseLoading()) return 20;
    viewer.viewBrowseFolder();
    if (viewer.browseMode() || viewer.currentPath() != output || viewer.currentUrl() != selectedUrl) return 21;
    int collectionResets = 0;
    int modelChanges = 0;
    QObject::connect(&viewer, &ViewerController::imageCollectionOpening, [&] { ++collectionResets; });
    QObject::connect(&viewer, &ViewerController::filesChanged, [&] { ++modelChanges; });
    viewer.returnToBrowse();
    viewer.openBrowseImage(second);
    if (viewer.browseMode() || viewer.currentPath() != second || collectionResets || modelChanges) return 22;
    return 0;
}
