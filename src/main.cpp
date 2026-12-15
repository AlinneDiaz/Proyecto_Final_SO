// Simulador de Sistemas Operativos - Equipo 13

#include <QApplication>
#include <QButtonGroup>
#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QtGlobal>

#include <algorithm>
#include <vector>

#include "simulador.h"
#include "widgets.h"

namespace {

const char* ESTILO = R"QSS(

QWidget#raiz {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #1a1446, stop:1 #0e0c28);
}
QDialog { background: #1a1446; }

QLabel { color: #e8e6ff; background: transparent; }

QLabel#titulo    { font-size: 20pt; font-weight: bold; color: #ffffff; }
QLabel#subtitulo { font-size: 11pt; color: #cfc9ff; }
QLabel#equipo {
    background: #3a2d8f; border: 1px solid #7c5cff; border-radius: 9px;
    padding: 5px 14px; font-weight: bold; color: #ffffff;
}

QFrame#panel {
    background: #1f1a52; border: 1px solid #4a3fa6; border-radius: 12px;
}
QLabel#tituloPanel { font-size: 13pt; font-weight: bold; color: #ffffff; }
QLabel#seccion     { font-size: 11pt; font-weight: bold; color: #ffffff; }
QLabel#subSeccion  { font-size: 10pt; font-weight: bold; color: #ffffff; }
QLabel#leyenda     { font-size: 9pt; color: #cfc9ff; }
QLabel#unidad      { color: #b9b3f0; }
QLabel#nota        { color: #cfc9ff; }

QLabel#ficha {
    background: #2a2468; border: 1px solid #40378a; border-radius: 9px;
    padding: 6px 10px;
}
QLabel#cicloActual {
    background: #2a2468; border: 1px solid #8f7cff; border-radius: 9px;
    padding: 4px 14px; font-size: 13pt; font-weight: bold; color: #ffffff;
}
QLabel#estado { font-weight: bold; padding-right: 4px; }
QLabel#cuadro {
    background: #1a1647; border: 1px solid #40378a; border-radius: 9px;
    padding: 8px 12px; font-size: 11pt;
}
QLabel#tarjetaInfo {
    background: transparent; color: #1e1850;
    padding: 6px 10px; font-size: 10pt;
}

QFrame#tarjetaMarco { background: #d9cdfb; border: none; border-radius: 10px; }
QScrollArea#tarjetaScroll { background: transparent; border: none; }
QScrollArea#tarjetaScroll > QWidget#qt_scrollarea_viewport { background: transparent; }
QFrame#tarjetaMarco QScrollBar:vertical {
    background: #bfaaf2; width: 14px; margin: 2px; border-radius: 7px;
}
QFrame#tarjetaMarco QScrollBar::handle:vertical {
    background: #5b3fd1; border-radius: 6px; min-height: 36px; margin: 1px;
}
QFrame#tarjetaMarco QScrollBar::handle:vertical:hover { background: #4a2fc0; }
QFrame#tarjetaMarco QScrollBar::add-line:vertical,
QFrame#tarjetaMarco QScrollBar::sub-line:vertical { height: 0; }

QRadioButton {
    color: #e8e6ff; background: #2a2468; border: 1px solid #40378a;
    border-radius: 8px; padding: 4px 6px; spacing: 6px;
}
QRadioButton:checked { border: 1px solid #5aa9ff; background: #2f2a78; }
QRadioButton:disabled { color: #8a86b8; }
QRadioButton::indicator {
    width: 14px; height: 14px; border-radius: 9px;
    border: 2px solid #8f86e0; background: #141133;
}
QRadioButton::indicator:checked {
    border: 2px solid #5aa9ff;
    background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5,
                                stop:0 #5aa9ff, stop:0.55 #5aa9ff,
                                stop:0.6 #141133, stop:1 #141133);
}

QSpinBox {
    background: #141133; color: #ffffff; border: 1px solid #5a4bc7;
    border-radius: 7px; padding: 2px 8px; font-size: 13pt; min-height: 24px;
}
QSpinBox:disabled { color: #8a86b8; border-color: #3a3478; }

QPushButton#simular, QPushButton#parar {
    color: #ffffff; font-weight: bold; font-size: 15pt;
    border-radius: 10px; padding: 10px 14px;
}
QPushButton#simular {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #3ddc6b, stop:1 #1fa044);
    border: 1px solid #7dffa4;
}
QPushButton#parar {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #f4504f, stop:1 #c42020);
    border: 1px solid #ff9a9a;
}
QPushButton#simular:disabled, QPushButton#parar:disabled {
    background: #2d2b52; color: #7f7ba8; border: 1px solid #3a3478;
}
QPushButton#accion {
    background: #7c4dff; color: #ffffff; font-weight: bold;
    border: 1px solid #a98bff; border-radius: 8px; padding: 6px 14px;
}
QPushButton#accion:hover    { background: #8d63ff; }
QPushButton#accion:disabled { background: #2d2b52; color: #7f7ba8; border-color: #3a3478; }

QTableWidget {
    background: #151238; color: #e8e6ff; border: 1px solid #40378a;
    border-radius: 8px; gridline-color: transparent;
}
QHeaderView::section {
    background: #2a2468; color: #ffffff; font-weight: bold;
    border: none; padding: 4px;
}
QScrollBar:vertical { background: #151238; width: 10px; margin: 0; }
QScrollBar::handle:vertical {
    background: #5a4bc7; border-radius: 5px; min-height: 24px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

QScrollArea#scrollMem {
    background: #0f0d2b; border: 1px solid #40378a; border-radius: 8px;
}
QScrollArea#scrollMem QScrollBar:horizontal {
    background: #151238; height: 16px; margin: 2px; border-radius: 7px;
}
QScrollArea#scrollMem QScrollBar::handle:horizontal {
    background: #7c5cff; border-radius: 6px; min-width: 48px; margin: 1px;
}
QScrollArea#scrollMem QScrollBar::handle:horizontal:hover { background: #9a80ff; }
QScrollArea#scrollMem QScrollBar::add-line:horizontal,
QScrollArea#scrollMem QScrollBar::sub-line:horizontal { width: 0; }

QPlainTextEdit {
    background: #151238; color: #e8e6ff; border: 1px solid #40378a;
    border-radius: 8px; padding: 6px;
}
QToolTip {
    background: #2a2468; color: #ffffff; border: 1px solid #8f7cff; padding: 4px;
}

)QSS";

struct Panel {
    QFrame* marco;
    QVBoxLayout* cuerpo;
    QHBoxLayout* cabecera;
    QLabel* titulo;
};

Panel crearPanel(const QString& titulo) {

    Panel p;

    p.marco = new QFrame;
    p.marco->setObjectName("panel");

    p.cuerpo = new QVBoxLayout(p.marco);
    p.cuerpo->setContentsMargins(12, 8, 12, 10);
    p.cuerpo->setSpacing(6);

    p.cabecera = new QHBoxLayout;
    p.titulo = new QLabel(titulo);
    p.titulo->setObjectName("tituloPanel");
    p.cabecera->addWidget(p.titulo);
    p.cabecera->addStretch();

    p.cuerpo->addLayout(p.cabecera);

    return p;
}

QLabel* crearEtiqueta(const QString& texto, const char* nombre) {
    QLabel* l = new QLabel(texto);
    l->setObjectName(nombre);
    return l;
}

QString htmlFicha(const QString& titulo, const QString& valor) {
    return "<span style='color:#b9b3f0; font-size:9pt;'>" + titulo + "</span><br>"
           "<span style='color:#ffffff; font-size:13pt; font-weight:bold;'>"
           + valor + "</span>";
}

QString htmlLeyenda() {
    return T("<span style='color:#4fb3f6'>■</span><span style='color:#b46cf5'>■</span> Proceso (en memoria) &nbsp;&nbsp; "
             "<span style='color:#6fe36a'>■</span> Hueco libre");
}

}

class VentanaPrincipal : public QWidget {
public:
    VentanaPrincipal() {

        setObjectName("raiz");
        setAttribute(Qt::WA_StyledBackground, true);
        setWindowTitle(T("Simulador de Sistemas Operativos - Equipo 13"));

        QVBoxLayout* raiz = new QVBoxLayout(this);
        raiz->setContentsMargins(14, 10, 14, 12);
        raiz->setSpacing(10);

        raiz->addLayout(crearEncabezado());

        QHBoxLayout* cuerpo = new QHBoxLayout;
        cuerpo->setSpacing(12);
        cuerpo->addWidget(crearPanelConfiguracion());
        cuerpo->addStretch(1);
        raiz->addLayout(cuerpo, 1);

        for (QRadioButton* rb : rbMemoria) {
            connect(rb, &QRadioButton::clicked, this, [this]() {
                spTamMax->setMaximum(memoriaSeleccionada());
            });
        }
    }

private:
    QWidget* contenedorConfig = nullptr;
    QRadioButton* rbPrimer = nullptr;
    QRadioButton* rbMejor = nullptr;
    std::vector<QRadioButton*> rbMemoria;
    std::vector<QRadioButton*> rbVelocidad;
    QSpinBox* spQuantum = nullptr;
    QSpinBox* spTamMax = nullptr;
    QSpinBox* spCuantoMax = nullptr;
    QPushButton* btnSimular = nullptr;
    QPushButton* btnParar = nullptr;

  
    QHBoxLayout* crearEncabezado() {

        QHBoxLayout* h = new QHBoxLayout;
        h->setSpacing(14);

        h->addWidget(crearEtiqueta(T("Simulador de Sistemas Operativos"), "titulo"));
        h->addWidget(crearEtiqueta(
            T("|   Administración de Memoria (Primer / Mejor Ajuste) + Planificación Round Robin"),
            "subtitulo"));
        h->addStretch();
        h->addWidget(crearEtiqueta(T("Equipo 13"), "equipo"));

        return h;
    }

    QHBoxLayout* crearFilaSpin(QSpinBox* sp, const QString& unidad) {

        QHBoxLayout* f = new QHBoxLayout;
        sp->setButtonSymbols(QAbstractSpinBox::NoButtons);
        sp->setMinimumWidth(110);
        f->addWidget(sp);
        f->addWidget(crearEtiqueta(unidad, "unidad"));
        f->addStretch();

        return f;
    }

    QWidget* crearPanelConfiguracion() {

        Panel pn = crearPanel(T("Configuración de la Simulación"));
        pn.marco->setFixedWidth(372);

        contenedorConfig = new QWidget;
        QVBoxLayout* v = new QVBoxLayout(contenedorConfig);
        v->setContentsMargins(0, 0, 0, 0);
        v->setSpacing(8);

        v->addWidget(crearEtiqueta(T("Algoritmo de ajuste"), "seccion"));

        rbPrimer = new QRadioButton(T("Primer ajuste\n(First Fit)"));
        rbMejor = new QRadioButton(T("Mejor ajuste\n(Best Fit)"));
        rbPrimer->setChecked(true);

        QButtonGroup* gAjuste = new QButtonGroup(this);
        gAjuste->addButton(rbPrimer);
        gAjuste->addButton(rbMejor);

        QHBoxLayout* fAj = new QHBoxLayout;
        fAj->addWidget(rbPrimer);
        fAj->addWidget(rbMejor);
        v->addLayout(fAj);

        v->addWidget(crearEtiqueta(T("Tamaño de memoria"), "seccion"));

        QButtonGroup* gMem = new QButtonGroup(this);
        QHBoxLayout* fMem = new QHBoxLayout;
        const char* textosMem[3] = {"1 MB\n(1024 KB)", "4 MB\n(4096 KB)", "8 MB\n(8192 KB)"};

        for (int i = 0; i < 3; i++) {
            QRadioButton* rb = new QRadioButton(T(textosMem[i]));
            gMem->addButton(rb);
            fMem->addWidget(rb);
            rbMemoria.push_back(rb);
        }
        rbMemoria[1]->setChecked(true);
        v->addLayout(fMem);

        v->addWidget(crearEtiqueta(T("Tamaño máximo de proceso"), "seccion"));
        spTamMax = new QSpinBox;
        spTamMax->setRange(1, 4096);
        spTamMax->setValue(1024);
        v->addLayout(crearFilaSpin(spTamMax, "KB"));

        v->addWidget(crearEtiqueta(T("Quantum del sistema"), "seccion"));
        spQuantum = new QSpinBox;
        spQuantum->setRange(1, 100000);
        spQuantum->setValue(4);
        v->addLayout(crearFilaSpin(spQuantum, T("unidades de tiempo")));

        v->addWidget(crearEtiqueta(T("Quantum máximo de proceso"), "seccion"));
        spCuantoMax = new QSpinBox;
        spCuantoMax->setRange(1, 100000);
        spCuantoMax->setValue(20);
        v->addLayout(crearFilaSpin(spCuantoMax, T("unidades de tiempo")));

        v->addWidget(crearEtiqueta(T("Velocidad de llegada de procesos"), "seccion"));

        QButtonGroup* gVel = new QButtonGroup(this);
        QHBoxLayout* fVel = new QHBoxLayout;
        const char* textosVel[3] = {"Lenta\n(5 s)", "Media\n(3 s)", "Rápida\n(1.5 s)"};

        for (int i = 0; i < 3; i++) {
            QRadioButton* rb = new QRadioButton(T(textosVel[i]));
            gVel->addButton(rb);
            fVel->addWidget(rb);
            rbVelocidad.push_back(rb);
        }
        rbVelocidad[1]->setChecked(true);
        v->addLayout(fVel);

        pn.cuerpo->addWidget(contenedorConfig);
        pn.cuerpo->addStretch();

        btnSimular = new QPushButton(T("▶  Simular"));
        btnSimular->setObjectName("simular");
        btnParar = new QPushButton(T("■  Parar"));
        btnParar->setObjectName("parar");
        btnParar->setEnabled(false);

        QHBoxLayout* fBot = new QHBoxLayout;
        fBot->addWidget(btnSimular);
        fBot->addWidget(btnParar);
        pn.cuerpo->addLayout(fBot);

        return pn.marco;
    }

    int memoriaSeleccionada() const {
        if (rbMemoria[0]->isChecked()) return 1024;
        if (rbMemoria[1]->isChecked()) return 4096;
        return 8192;
    }

    int intervaloSeleccionado() const {
        if (rbVelocidad[0]->isChecked()) return 5000;
        if (rbVelocidad[1]->isChecked()) return 3000;
        return 1500;
    }
};

int main(int argc, char* argv[]) {

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QApplication app(argc, argv);

    QApplication::setStyle("Fusion");

    QFont fuente = app.font();
    fuente.setPointSize(10);
    app.setFont(fuente);

    app.setStyleSheet(ESTILO);

    VentanaPrincipal ventana;

    QRect pantalla = QGuiApplication::primaryScreen()->availableGeometry();
    ventana.resize(std::min(1500, pantalla.width() - 40),
                   std::min(900, pantalla.height() - 60));

    ventana.show();

    return app.exec();
}
