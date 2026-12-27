#include <QtWidgets>
#include <QtNetwork>
#include <memory>
#include "logic.h"

class Window : public QWidget {
public:
    Window() {
        setWindowTitle("Быки и коровы");
        resize(600, 720);
        auto *root = new QVBoxLayout(this);

        root->setContentsMargins(24, 20, 24, 24);
        root->setSpacing(12);
        auto *title = new QLabel("БЫКИ И КОРОВЫ");
        title->setObjectName("title");
        title->setAlignment(Qt::AlignCenter);
        root->addWidget(title);
        auto *legend = new QLabel("<span style='color:#22c55e'>●</span> на месте &nbsp; "
                                  "<span style='color:#eab308'>●</span> не на месте &nbsp; "
                                  "<span style='color:#64748b'>●</span> нет в числе");
        legend->setAlignment(Qt::AlignCenter);
        root->addWidget(legend);

        secret = new QLineEdit;
        secret->setPlaceholderText("Ваше число: 4 разные цифры");
        secret->setEchoMode(QLineEdit::Password);
        secret->setMaxLength(4);
        root->addWidget(secret);

        host = new QLineEdit(qEnvironmentVariable("BC_HOST", "127.0.0.1"));
        port = new QLineEdit(qEnvironmentVariable("BC_PORT", "5555"));
        port->setMaximumWidth(70);
        auto *addr = new QHBoxLayout;
        addr->addWidget(host);
        addr->addWidget(port);
        root->addLayout(addr);

        auto *modes = new QHBoxLayout;
        auto addButton = [&](const QString &text, auto slot) {
            auto *b = new QPushButton(text);
            b->setAutoDefault(false);
            modes->addWidget(b);
            connect(b, &QPushButton::clicked, this, slot);
        };
        addButton("Создать игру", [this] { createGame(); });
        addButton("Подключиться", [this] { joinGame(); });
        addButton("Играть с ботом", [this] { botGame(); });
        root->addLayout(modes);

        status = new QLabel("Загадайте число и выберите режим");
        status->setWordWrap(true);
        status->setObjectName("status");
        status->setAlignment(Qt::AlignCenter);
        root->addWidget(status);

        auto *columns = new QHBoxLayout;
        mine = column(columns, "Мои попытки");
        theirs = column(columns, "Попытки соперника");
        root->addLayout(columns, 1);

        guess = new QLineEdit;
        guess->setPlaceholderText("Ваша догадка");
        guess->setMaxLength(4);
        send = new QPushButton("Проверить");
        send->setObjectName("primary");
        auto *bottom = new QHBoxLayout;
        bottom->addWidget(guess);
        bottom->addWidget(send);
        root->addLayout(bottom);
        connect(send, &QPushButton::clicked, this, [this] { makeGuess(); });
        connect(guess, &QLineEdit::returnPressed, this, [this] { makeGuess(); });
        setTurn(false);
    }

private:
    QLineEdit *secret, *host, *port, *guess;
    QPushButton *send;
    QLabel *status;
    QVBoxLayout *mine, *theirs;
    QTcpServer *server = nullptr;
    QTcpSocket *socket = nullptr;
    std::unique_ptr<Bot> bot;
    std::string my, botSecret;
    bool myTurn = false, playing = false, isHost = false;

    QVBoxLayout *column(QHBoxLayout *parent, const QString &title) {
        auto *box = new QGroupBox(title);
        auto *outer = new QVBoxLayout(box);
        auto *area = new QScrollArea;
        auto *inner = new QWidget;
        auto *list = new QVBoxLayout(inner);
        list->setAlignment(Qt::AlignTop);
        area->setWidget(inner);
        area->setWidgetResizable(true);
        outer->addWidget(area);
        parent->addWidget(box);
        return list;
    }

    void addRow(QVBoxLayout *list, const std::string &number, const std::string &marks) {
        auto *row = new QWidget;
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        for (int i = 0; i < 4; ++i) {
            auto *cell = new QLabel(QString(QChar(number[i])));
            cell->setFixedSize(42, 42);
            cell->setAlignment(Qt::AlignCenter);
            const char *color = marks[i] == 'G' ? "#22c55e" : marks[i] == 'Y' ? "#eab308" : "#475569";
            cell->setStyleSheet(QString("background:%1;color:white;font-size:20px;font-weight:bold;border-radius:10px;").arg(color));
            h->addWidget(cell);
        }
        list->addWidget(row);
    }

    void setTurn(bool mineNow) {
        myTurn = mineNow;
        guess->setEnabled(mineNow);
        send->setEnabled(mineNow);
        if (mineNow) guess->setFocus();
        if (playing) status->setText(mineNow ? "Ваш ход" : "Ход соперника…");
    }

    void finish(const QString &text) {
        playing = false;
        setTurn(false);
        status->setText(text);
    }

    bool reset() {
        playing = false;
        setTurn(false);
        bot.reset();
        if (socket) { socket->disconnect(this); socket->abort(); socket->deleteLater(); socket = nullptr; }
        if (server) { server->close(); server->deleteLater(); server = nullptr; }
        for (auto *list : {mine, theirs})
            while (auto *item = list->takeAt(0)) { delete item->widget(); delete item; }
        my = secret->text().toStdString();
        if (!isValid(my)) status->setText("Сначала загадайте 4 разные цифры");
        return isValid(my);
    }

    void botGame() {
        if (!reset()) return;
        bot = std::make_unique<Bot>();
        botSecret = randomSecret();
        playing = true;
        setTurn(true);
    }

    void createGame() {
        if (!reset()) return;
        isHost = true;
        server = new QTcpServer(this);
        if (!server->listen(QHostAddress::Any, port->text().toUShort())) {
            status->setText("Не удалось открыть порт: " + server->errorString());
            return;
        }
        status->setText("Жду соперника на порту " + port->text());
        connect(server, &QTcpServer::newConnection, this, [this] {
            attach(server->nextPendingConnection());
            server->close();
            sendLine("READY");
        });
    }

    void joinGame() {
        if (!reset()) return;
        isHost = false;
        attach(new QTcpSocket(this));
        connect(socket, &QTcpSocket::connected, this, [this] { sendLine("READY"); });
        status->setText("Подключаюсь…");
        socket->connectToHost(host->text(), port->text().toUShort());
    }

    void attach(QTcpSocket *s) {
        socket = s;
        connect(socket, &QTcpSocket::readyRead, this, [this] {
            while (socket && socket->canReadLine())
                handle(QString::fromUtf8(socket->readLine()).trimmed().split(' '));
        });
        connect(socket, &QTcpSocket::disconnected, this, [this] {
            if (playing) finish("Соперник отключился");
        });
        connect(socket, &QTcpSocket::errorOccurred, this, [this] {
            finish("Ошибка сети: " + socket->errorString());
        });
    }

    void sendLine(const QString &line) { socket->write((line + "\n").toUtf8()); }

    void handle(const QStringList &msg) {
        if (msg[0] == "READY") {
            playing = true;
            setTurn(isHost);
            return;
        }
        if (!playing || msg.size() < 2) return;
        const std::string number = msg[1].toStdString();
        if (!isValid(number)) return;
        if (msg[0] == "G" && !myTurn) {
            const std::string marks = score(my, number);
            addRow(theirs, number, marks);
            sendLine("R " + msg[1] + " " + QString::fromStdString(marks));
            if (marks == "GGGG") finish("Вы проиграли: число отгадано");
            else setTurn(true);
        } else if (msg[0] == "R" && msg.size() == 3 && msg[2].size() == 4) {
            const std::string marks = msg[2].toStdString();
            addRow(mine, number, marks);
            if (marks == "GGGG") finish("Победа!");
        }
    }

    void makeGuess() {
        const std::string g = guess->text().toStdString();
        if (!playing || !myTurn) return;
        if (!isValid(g)) { status->setText("Нужны 4 разные цифры"); return; }
        guess->clear();
        if (!bot) {
            setTurn(false);
            sendLine("G " + QString::fromStdString(g));
            return;
        }
        const std::string marks = score(botSecret, g);
        addRow(mine, g, marks);
        if (marks == "GGGG") { finish("Победа!"); return; }
        const std::string b = bot->next();
        const std::string botMarks = score(my, b);
        bot->apply(b, botMarks);
        addRow(theirs, b, botMarks);
        if (botMarks == "GGGG")
            finish("Бот победил. Его число: " + QString::fromStdString(botSecret));
        else status->setText("Ваш ход");
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { background: #0f172a; color: #e2e8f0; font-size: 14px; }
        QLabel, QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: none; }
        QLabel#title { font-size: 28px; font-weight: bold; color: #a5b4fc; }
        QLabel#status { background: #1e293b; border-radius: 10px; padding: 10px; font-size: 16px; }
        QLineEdit { background: #1e293b; border: 2px solid #334155; border-radius: 10px; padding: 8px 12px; }
        QLineEdit:focus { border-color: #818cf8; }
        QPushButton { background: #334155; border: none; border-radius: 10px; padding: 10px 14px; }
        QPushButton:hover { background: #475569; }
        QPushButton#primary { background: #6366f1; font-weight: bold; }
        QPushButton#primary:hover { background: #818cf8; }
        QPushButton:disabled, QPushButton#primary:disabled { background: #1e293b; color: #64748b; }
        QGroupBox { border: 1px solid #334155; border-radius: 12px; margin-top: 12px; padding-top: 10px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; }
    )");
    Window w;
    w.show();
    return app.exec();
}
