#include <QApplication>
#include "game.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);

    // 存档路径由这两个名字决定（SRS 6.1）：
    //   ~/Library/Application Support/FlyBird/save_data.json  (macOS)
    //   C:/Users/<用户名>/AppData/Roaming/FlyBird/save_data.json  (Windows)
    QCoreApplication::setOrganizationName(QStringLiteral("HUST-CS"));
    QCoreApplication::setApplicationName(QStringLiteral("FlyBird"));

    Game game;
    game.show();

    return a.exec();
}