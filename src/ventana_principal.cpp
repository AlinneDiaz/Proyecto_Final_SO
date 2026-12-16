// Simulador de Sistemas Operativos - Equipo 13

#include <QApplication>
#include <QButtonGroup>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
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

#include "logica_simulador.h"
#include "widgets_visualizacion.h"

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
        cuerpo->addLayout(crearZonaDerecha(), 1);
        raiz->addLayout(cuerpo, 1);

        // cada tick del reloj es un ciclo de la simulacion
        reloj = new QTimer(this);
        connect(reloj, &QTimer::timeout, this, [this]() { siguienteCiclo(); });

        connect(btnSimular, &QPushButton::clicked, this, [this]() { iniciarSimulacion(); });
        connect(btnParar,   &QPushButton::clicked, this, [this]() { detenerSimulacion(); });

        for (QRadioButton* rb : rbMemoria) {
            connect(rb, &QRadioButton::clicked, this, [this]() {
                spTamMax->setMaximum(memoriaSeleccionada());
            });
        }

        connect(btnBuscar, &QPushButton::clicked, this, [this]() {
            mostrarCiclo(spBuscar->value());
            irAFilasDelCiclo(spBuscar->value());
        });
        connect(btnSeguir, &QPushButton::clicked, this, [this]() {
            mostrarCiclo(sim.cicloActual());
            tabla->scrollToTop();
        });
        connect(btnRegistro, &QPushButton::clicked, this, [this]() { mostrarRegistroAjuste(false); });
        connect(btnExportar, &QPushButton::clicked, this, [this]() { exportarRegistro(); });
        connect(btnAmpliar,  &QPushButton::clicked, this, [this]() { abrirMemoriaAmpliada(); });
        memoriaGrande->alDobleClic = [this]() { abrirMemoriaAmpliada(); };

        connect(tabla, &QTableWidget::cellClicked, this, [this](int fila, int) {
            QTableWidgetItem* it = tabla->item(fila, 0);
            if (it) {
                mostrarCiclo(it->data(Qt::UserRole).toInt());
            }
        });

        limpiarVista();
    }

private:
    Simulador sim;
    QTimer* reloj = nullptr;
    bool corriendo = false;
    bool siguiendo = true;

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

    QLabel* lblEstado = nullptr;
    QLabel* lblCiclo = nullptr;
    QLabel* fAjuste = nullptr;
    QLabel* fMemoria = nullptr;
    QLabel* fQuantum = nullptr;
    QLabel* fTamMax = nullptr;
    QLabel* fCuantoMax = nullptr;
    QLabel* fContadores = nullptr;

    QLabel* tituloMemoria = nullptr;
    MemoriaWidget* memoriaGrande = nullptr;
    QLabel* lblOcupacion = nullptr;
    QPushButton* btnAmpliar = nullptr;

    QDialog* dlgMemoria = nullptr;
    MemoriaDetalleWidget* memDetalle = nullptr;
    QLabel* lblDlgResumen = nullptr;

    ColaWidget* colaWidget = nullptr;
    QLabel* lblEjecucion = nullptr;

    QTableWidget* tabla = nullptr;
    QSpinBox* spBuscar = nullptr;
    QPushButton* btnBuscar = nullptr;
    QPushButton* btnRegistro = nullptr;
    QPushButton* btnExportar = nullptr;

    QLabel* tituloDetalles = nullptr;
    QPushButton* btnSeguir = nullptr;
    QLabel* lblInfo = nullptr;
    QLabel* lblCompleta = nullptr;
    MemoriaWidget* memCompleta = nullptr;
    QLabel* lblAntes = nullptr;
    MemoriaWidget* memAntes = nullptr;
    QLabel* lblDespues = nullptr;
    MemoriaWidget* memDespues = nullptr;

  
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

    QVBoxLayout* crearZonaDerecha() {

        QVBoxLayout* v = new QVBoxLayout;
        v->setSpacing(10);

        Panel pr = crearPanel(T("Simulación en tiempo real"));

        lblEstado = crearEtiqueta("", "estado");
        lblCiclo = crearEtiqueta("", "cicloActual");
        pr.cabecera->addWidget(lblEstado);
        pr.cabecera->addWidget(lblCiclo);

        QHBoxLayout* fichas = new QHBoxLayout;
        fichas->setSpacing(8);

        QLabel** punteros[6] = {&fAjuste, &fMemoria, &fQuantum,
                                &fTamMax, &fCuantoMax, &fContadores};

        for (int i = 0; i < 6; i++) {
            QLabel* f = crearEtiqueta("", "ficha");
            f->setTextFormat(Qt::RichText);
            *punteros[i] = f;
            fichas->addWidget(f, 1);
        }

        pr.cuerpo->addLayout(fichas);
        v->addWidget(pr.marco);

        Panel pm = crearPanel("Memoria");
        tituloMemoria = pm.titulo;

        btnAmpliar = new QPushButton(T("Ampliar memoria"));
        btnAmpliar->setObjectName("accion");
        btnAmpliar->setToolTip(T("Abre la memoria en una ventana más grande, con los datos de cada proceso.\n"
                                 "También se abre con doble clic sobre la barra."));
        pm.cabecera->addWidget(btnAmpliar);

        memoriaGrande = new MemoriaWidget(ModoMemoria::Grande);
        pm.cuerpo->addWidget(memoriaGrande);

        QHBoxLayout* fLey = new QHBoxLayout;
        QLabel* leyenda = crearEtiqueta(htmlLeyenda(), "nota");
        leyenda->setTextFormat(Qt::RichText);
        lblOcupacion = crearEtiqueta("", "nota");
        fLey->addWidget(leyenda);
        fLey->addStretch();
        fLey->addWidget(lblOcupacion);
        pm.cuerpo->addLayout(fLey);

        v->addWidget(pm.marco);

        QHBoxLayout* fila3 = new QHBoxLayout;
        fila3->setSpacing(10);

        Panel pc = crearPanel(T("Cola Round Robin"));
        colaWidget = new ColaWidget;
        pc.cuerpo->addWidget(colaWidget);
        fila3->addWidget(pc.marco, 1);

        Panel pe = crearPanel(T("Proceso en ejecución"));
        lblEjecucion = crearEtiqueta("", "nota");
        lblEjecucion->setTextFormat(Qt::RichText);
        lblEjecucion->setMinimumHeight(40);
        lblEjecucion->setWordWrap(true);
        pe.cuerpo->addWidget(lblEjecucion);
        fila3->addWidget(pe.marco, 1);

        v->addLayout(fila3);

        QHBoxLayout* fila4 = new QHBoxLayout;
        fila4->setSpacing(10);

        QVBoxLayout* colIzq = new QVBoxLayout;
        colIzq->setSpacing(10);

        Panel pg = crearPanel(T("Registro de la simulación"));

        btnExportar = new QPushButton(T("Exportar"));
        btnExportar->setObjectName("accion");
        btnExportar->setToolTip(T("Guardar el registro en un archivo CSV (Excel) o de texto"));
        pg.cabecera->addWidget(btnExportar);

        tabla = new QTableWidget(0, 2);
        tabla->setHorizontalHeaderLabels(QStringList() << T("Ciclo") << T("Evento"));
        tabla->verticalHeader()->setVisible(false);
        tabla->verticalHeader()->setDefaultSectionSize(26);
        tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tabla->setSelectionMode(QAbstractItemView::NoSelection);
        tabla->setFocusPolicy(Qt::NoFocus);
        tabla->setShowGrid(false);
        tabla->setWordWrap(false);
        tabla->setTextElideMode(Qt::ElideRight);
        tabla->setMinimumHeight(110);
        tabla->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
        tabla->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        tabla->setColumnWidth(0, 62);
        pg.cuerpo->addWidget(tabla, 1);
        colIzq->addWidget(pg.marco, 1);

        Panel pb = crearPanel(T("Buscar ciclo"));

        QHBoxLayout* fBus = new QHBoxLayout;
        spBuscar = new QSpinBox;
        spBuscar->setRange(1, 1);
        spBuscar->setMinimumWidth(80);
        btnBuscar = new QPushButton(T("Buscar"));
        btnBuscar->setObjectName("accion");
        btnRegistro = new QPushButton(T("Registro del ajuste"));
        btnRegistro->setObjectName("accion");
        fBus->addWidget(spBuscar);
        fBus->addWidget(btnBuscar);
        fBus->addStretch();
        fBus->addWidget(btnRegistro);
        pb.cuerpo->addLayout(fBus);
        colIzq->addWidget(pb.marco);

        fila4->addLayout(colIzq, 5);

        Panel pd = crearPanel(T("Detalles del ciclo"));
        tituloDetalles = pd.titulo;

        btnSeguir = new QPushButton(T("Ir al ciclo actual"));
        btnSeguir->setObjectName("accion");
        btnSeguir->hide();
        pd.cabecera->addWidget(btnSeguir);

        QHBoxLayout* cuerpoDet = new QHBoxLayout;
        cuerpoDet->setSpacing(10);

        lblInfo = crearEtiqueta("", "tarjetaInfo");
        lblInfo->setTextFormat(Qt::RichText);
        lblInfo->setWordWrap(true);
        lblInfo->setAlignment(Qt::AlignTop | Qt::AlignLeft);

        QScrollArea* scrollInfo = new QScrollArea;
        scrollInfo->setObjectName("tarjetaScroll");
        scrollInfo->setWidgetResizable(true);
        scrollInfo->setFrameShape(QFrame::NoFrame);
        scrollInfo->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scrollInfo->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        scrollInfo->viewport()->setAutoFillBackground(false);
        scrollInfo->setWidget(lblInfo);

        QFrame* marcoInfo = new QFrame;
        marcoInfo->setObjectName("tarjetaMarco");
        marcoInfo->setMinimumWidth(270);
        QVBoxLayout* vInfo = new QVBoxLayout(marcoInfo);
        vInfo->setContentsMargins(4, 6, 4, 6);
        vInfo->addWidget(scrollInfo);

        cuerpoDet->addWidget(marcoInfo, 4);

        QVBoxLayout* der = new QVBoxLayout;
        der->setSpacing(4);

        lblCompleta = crearEtiqueta("", "subSeccion");
        lblCompleta->setAlignment(Qt::AlignCenter);
        memCompleta = new MemoriaWidget(ModoMemoria::Pequena);

        lblAntes = crearEtiqueta("", "subSeccion");
        lblAntes->setAlignment(Qt::AlignCenter);
        memAntes = new MemoriaWidget(ModoMemoria::Zoom);

        lblDespues = crearEtiqueta("", "subSeccion");
        lblDespues->setAlignment(Qt::AlignCenter);
        memDespues = new MemoriaWidget(ModoMemoria::Zoom);

        der->addWidget(lblCompleta);
        der->addWidget(memCompleta);
        der->addSpacing(4);
        der->addWidget(lblAntes);
        der->addWidget(memAntes);
        der->addWidget(lblDespues);
        der->addWidget(memDespues);
        der->addStretch();
        cuerpoDet->addLayout(der, 7);

        pd.cuerpo->addLayout(cuerpoDet, 1);

        QLabel* leyDet = crearEtiqueta(
            T("<span style='color:#4fb3f6'>■</span><span style='color:#b46cf5'>■</span> Proceso &nbsp; "
              "<span style='color:#6fe36a'>■</span> Hueco libre &nbsp; "
              "<span style='color:#ffb04d'>■</span> Proceso nuevo &nbsp; "
              "<span style='color:#ffe14d'>□</span> Hueco elegido &nbsp; "
              "<span style='color:#ffe14d'>▬</span> Zona ampliada &nbsp; "
              "<span style='color:#ffffff'>□</span> Atiende Round Robin"),
            "leyenda");
        leyDet->setTextFormat(Qt::RichText);
        pd.cuerpo->addWidget(leyDet);

        fila4->addWidget(pd.marco, 8);

        v->addLayout(fila4, 1);

        return v;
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

  
    
    void iniciarSimulacion() {

        spQuantum->interpretText();
        spTamMax->interpretText();
        spCuantoMax->interpretText();

        int memTotal = memoriaSeleccionada();
        int algoritmo = rbPrimer->isChecked() ? 1 : 2;

        sim.iniciar(algoritmo, memTotal,
                    spQuantum->value(), spTamMax->value(), spCuantoMax->value());

        corriendo = true;
        siguiendo = true;

        limpiarVista();

        contenedorConfig->setEnabled(false);
        btnSimular->setEnabled(false);
        btnParar->setEnabled(true);

        fAjuste->setText(htmlFicha("Ajuste:", T(sim.nombreAjuste())));
        fMemoria->setText(htmlFicha("Memoria:", QString("%1 KB").arg(memTotal)));
        fQuantum->setText(htmlFicha("Quantum:", QString::number(sim.quantum)));
        fTamMax->setText(htmlFicha(T("Tam. máx. proc.:"), QString("%1 KB").arg(sim.maxTamanoKB)));
        fCuantoMax->setText(htmlFicha(T("Quantum máx.:"), QString::number(sim.maxCuanto)));
        tituloMemoria->setText(QString("Memoria (%1 KB)").arg(memTotal));

        ponerEstado("#6fe36a", T("En ejecución"));

        siguienteCiclo();
        reloj->start(intervaloSeleccionado());
    }

    // Parar: la simulacion se detiene en ese momento
    void detenerSimulacion() {

        if (!corriendo) {
            return;
        }

        finalizar();
    }

    void finalizar() {

        reloj->stop();
        corriendo = false;

        contenedorConfig->setEnabled(true);
        btnSimular->setEnabled(true);
        btnParar->setEnabled(false);

        ponerEstado("#b9b3f0", T("Detenida"));

        mostrarRegistroAjuste(true);
    }

    void siguienteCiclo() {

        const Ciclo& c = sim.paso();
        int numero = c.numero;

        agregarAlRegistro(c);
        actualizarVistaActual(c);

        spBuscar->setMaximum(numero);

        if (siguiendo) {
            mostrarCiclo(numero);
        }
    }

    void ponerEstado(const QString& color, const QString& texto) {
        lblEstado->setText("<span style='color:" + color + ";'>&#9679;</span> " + texto);
        lblEstado->setTextFormat(Qt::RichText);
    }

    void limpiarVista() {

        lblEstado->setText("");
        ponerEstado("#9a95d6", T("Detenida"));
        lblCiclo->setText(T("Ciclo actual:  —"));

        fAjuste->setText(htmlFicha("Ajuste:", T("—")));
        fMemoria->setText(htmlFicha("Memoria:", T("—")));
        fQuantum->setText(htmlFicha("Quantum:", T("—")));
        fTamMax->setText(htmlFicha(T("Tam. máx. proc.:"), T("—")));
        fCuantoMax->setText(htmlFicha(T("Quantum máx.:"), T("—")));
        fContadores->setText(
            "<span style='color:#b9b3f0;'>Generados:</span> <b>0</b><br>"
            "<span style='color:#b9b3f0;'>Terminados:</span> <b>0</b>");

        tituloMemoria->setText("Memoria");
        memoriaGrande->setBloques({});
        memoriaGrande->setResaltarId(-1);
        lblOcupacion->setText("");
        refrescarMemoriaAmpliada();

        colaWidget->setCola({});
        lblEjecucion->setText(T("—"));

        tabla->setRowCount(0);
        spBuscar->setRange(1, 1);
        spBuscar->setValue(1);

        tituloDetalles->setText(T("Detalles del ciclo"));
        btnSeguir->hide();
        lblInfo->setText(T("Configura la simulación y presiona <b>Simular</b>."));
        lblCompleta->setText("");
        lblAntes->setText("");
        lblDespues->setText("");
        memCompleta->setBloques({});
        memCompleta->setMarca(-1, -1);
        memCompleta->setNuevoId(-1);
        memAntes->setBloques({});
        memDespues->setBloques({});
        memAntes->setHuecoSeleccionado(-1);
        memAntes->setResaltarId(-1);
        memDespues->setNuevoId(-1);
        memDespues->setResaltarId(-1);
    }

    void actualizarVistaActual(const Ciclo& c) {

        lblCiclo->setText(T("Ciclo actual:  ") + QString::number(c.numero));

        fContadores->setText(
            "<span style='color:#b9b3f0;'>Generados:</span> <b>" + QString::number(c.generados) + "</b><br>"
            "<span style='color:#b9b3f0;'>Terminados:</span> <b>" + QString::number(c.terminados) + "</b>");

        memoriaGrande->setBloques(sim.memoria);
        memoriaGrande->setResaltarId(c.atendio && !c.termino ? c.atendidoAntes.id : -1);

        int ocupada = 0;
        for (const auto& b : sim.memoria) {
            if (!b.libre) {
                ocupada += b.tamano;
            }
        }
        int libre = sim.memoriaTotal - ocupada;
        double pOcupada = 100.0 * ocupada / sim.memoriaTotal;

        lblOcupacion->setText(
            T("Memoria ocupada: %1 KB (%2%)   |   Memoria libre: %3 KB (%4%)")
                .arg(ocupada).arg(pOcupada, 0, 'f', 1)
                .arg(libre).arg(100.0 - pOcupada, 0, 'f', 1));

        colaWidget->setCola(sim.colaRR);

        refrescarMemoriaAmpliada();

        if (!c.atendio) {
            lblEjecucion->setText(T("No hay procesos para ejecutar"));
        } else {
            QString t = "Atiende: <b>" + textoQt(c.atendidoAntes) + "</b> &nbsp;&nbsp; "
                        "Ejecuta: <b>" + QString::number(c.ejecutado) + "</b> &rarr; "
                        "Restante: <b>" + QString::number(c.atendidoDespues.cuanto) + "</b>";

            if (c.termino) {
                t += T(" &nbsp;&nbsp; <span style='color:#6fe36a;'>termina y libera %1 KB</span>")
                         .arg(c.libera);
            }

            lblEjecucion->setText(t);
        }
    }

    std::vector<QString> lineasDelCiclo(const Ciclo& c) const {

        std::vector<QString> l;

        if (c.entro) {
            QString t = "Entra " + textoQt(c.nuevo) + T(" en el hueco #%1").arg(c.hueco);
            t += (c.sobran > 0) ? T(", sobraron %1 KB.").arg(c.sobran)
                                : T(", ajuste exacto.");
            l.push_back(t);
        } else {
            l.push_back(T("Memoria llena: el proceso en espera no cabe en ningún hueco."));
        }

        if (c.atendio) {

            l.push_back("Atiende " + textoQt(c.atendidoAntes) + T(" → ")
                        + textoQt(c.atendidoDespues) + ".");

            if (c.termino) {
                QString t = "Termina " + textoQt(c.atendidoDespues)
                            + T(", libera %1 KB").arg(c.libera);
                t += c.unioHuecos ? T(" (une huecos).") : ".";
                l.push_back(t);
            }

        } else {
            l.push_back(T("No hay procesos para ejecutar."));
        }

        return l;
    }

    void pintarFila(int fila, bool seleccionada) {

        QColor fondo = seleccionada ? QColor("#b9a2f5") : QColor("#151238");
        QColor texto = seleccionada ? QColor("#1a1445") : QColor("#e8e6ff");

        for (int col = 0; col < 2; col++) {
            QTableWidgetItem* it = tabla->item(fila, col);
            if (it) {
                it->setBackground(QBrush(fondo));
                it->setForeground(QBrush(texto));
            }
        }
    }

    void agregarAlRegistro(const Ciclo& c) {

        std::vector<QString> lineas = lineasDelCiclo(c);

        for (size_t k = 0; k < lineas.size(); k++) {

            int fila = (int)k;
            tabla->insertRow(fila);

            QTableWidgetItem* it0 = new QTableWidgetItem(QString::number(c.numero));
            it0->setTextAlignment(Qt::AlignCenter);
            it0->setData(Qt::UserRole, c.numero);

            QTableWidgetItem* it1 = new QTableWidgetItem(lineas[k]);
            it1->setData(Qt::UserRole, c.numero);
            it1->setToolTip(lineas[k]);

            tabla->setItem(fila, 0, it0);
            tabla->setItem(fila, 1, it1);

            pintarFila(fila, false);
        }

        if (siguiendo) {
            tabla->scrollToTop();
        }
    }

    void resaltarFilas(int ciclo) {

        for (int fila = 0; fila < tabla->rowCount(); fila++) {
            QTableWidgetItem* it = tabla->item(fila, 0);
            if (it) {
                pintarFila(fila, it->data(Qt::UserRole).toInt() == ciclo);
            }
        }
    }

    void irAFilasDelCiclo(int ciclo) {

        for (int fila = 0; fila < tabla->rowCount(); fila++) {
            QTableWidgetItem* it = tabla->item(fila, 0);
            if (it && it->data(Qt::UserRole).toInt() == ciclo) {
                tabla->scrollToItem(it, QAbstractItemView::PositionAtTop);
                return;
            }
        }
    }

    void mostrarCiclo(int n) {

        if (n < 1 || n > sim.cicloActual()) {
            return;
        }

        const Ciclo& c = sim.historial[n - 1];

        siguiendo = (n == sim.cicloActual());
        btnSeguir->setVisible(!siguiendo);
        resaltarFilas(n);

        tituloDetalles->setText(T("Detalles del ciclo %1").arg(n));

        QString info;

        auto fila = [&info](const QString& etiqueta, const QString& valor) {
            info += "<div style='margin-bottom:3px;'>&#8226; " + etiqueta
                    + " <b>" + valor + "</b></div>";
        };

        if (c.entro) {

            fila(T("Proceso que entra:"), textoQt(c.nuevo));
            fila(T("Hueco donde entró:"), QString("#%1").arg(c.hueco));
            fila(T("Espacio sobrante:"),
                 c.sobran > 0 ? QString("%1 KB").arg(c.sobran) : T("0 KB (ajuste exacto)"));
            fila(T("Huecos antes del ajuste:"), QString::number(c.huecosAntes));
            fila(T("Huecos donde cabía:"), QString::number(c.huecosCaben));
            fila(T("Se guarda en el registro del ajuste:"),
                 c.registrado ? T("Sí") : T("No (pide 3 o más huecos y cabida en 3)"));

        } else {

            fila(T("Proceso en espera:"), QString("%1 KB").arg(c.nuevo.tamano));
            fila(T("Resultado:"), T("no cabe en ningún hueco"));
            fila(T("Huecos libres:"), QString::number(c.huecosAntes));
        }

        if (c.atendio) {

            fila(T("Round Robin: atiende"),
                 textoQt(c.atendidoAntes) + T(" → ") + textoQt(c.atendidoDespues));

            if (c.termino) {
                fila(T("Termina y libera:"),
                     QString("%1 KB").arg(c.libera) + (c.unioHuecos ? T(" (une huecos)") : ""));
            }

        } else {
            fila(T("Round Robin:"), T("no hay procesos para ejecutar"));
        }

        lblInfo->setText(info);

        const std::vector<Bloque>& completa =
            (c.zona == 1) ? c.memoriaTrasAsignar : c.memoriaDespues;

        memCompleta->setBloques(completa);
        memCompleta->setNuevoId(c.entro ? c.nuevo.id : -1);

        if (c.zona == 0) {

            lblCompleta->setText(T("Memoria completa (%1 KB)").arg(sim.memoriaTotal));
            lblAntes->setText(T("Sin cambios en memoria en este ciclo"));
            lblDespues->setText("");
            memCompleta->setMarca(-1, -1);
            memAntes->setBloques({});
            memDespues->setBloques({});
            return;
        }

        const std::vector<Bloque>& fotoAntes =
            (c.zona == 1) ? c.memoriaAntes : c.memoriaTrasAsignar;
        const std::vector<Bloque>& fotoDespues =
            (c.zona == 1) ? c.memoriaTrasAsignar : c.memoriaDespues;

        int pAntes = 0, pDesp = 0, pTop = 0, uTop = 0;

        std::vector<Bloque> zAntes = Simulador::bloquesEnZona(
            fotoAntes, c.zonaDesde, c.zonaHasta, &pAntes);
        std::vector<Bloque> zDesp = Simulador::bloquesEnZona(
            fotoDespues, c.zonaDesde, c.zonaHasta, &pDesp);
        Simulador::bloquesEnZona(completa, c.zonaDesde, c.zonaHasta, &pTop, &uTop);

        lblCompleta->setText(
            T("Memoria completa · zona ampliada: %1–%2 KB")
                .arg(c.zonaDesde).arg(c.zonaHasta));
        memCompleta->setMarca(pTop, uTop);

        memAntes->setBloques(zAntes);
        memDespues->setBloques(zDesp);
        memAntes->setHuecoSeleccionado(-1);
        memAntes->setResaltarId(-1);
        memDespues->setNuevoId(-1);
        memDespues->setResaltarId(-1);

        if (c.zona == 1) {

            lblAntes->setText(n > 1 ? T("Zoom · ciclo anterior (sin el proceso)")
                                    : T("Zoom · inicio (sin el proceso)"));
            lblDespues->setText(
                T("Zoom · ciclo %1 (con el proceso %2 colocado)").arg(n).arg(c.nuevo.id));

            memAntes->setHuecoSeleccionado(c.hueco - pAntes);
            memDespues->setNuevoId(c.nuevo.id);

        } else if (c.zona == 2) {

            lblAntes->setText(T("Zoom · antes de que termine el proceso %1")
                                  .arg(c.atendidoAntes.id));
            lblDespues->setText(T("Zoom · después: libera %1 KB%2")
                                    .arg(c.libera)
                                    .arg(c.unioHuecos ? T(" (une huecos)") : QString()));

            memAntes->setResaltarId(c.atendidoAntes.id);

        } else {

            lblAntes->setText(T("Zoom · antes del turno Round Robin"));
            lblDespues->setText(T("Zoom · después del turno (proceso %1: %2 → %3)")
                                    .arg(c.atendidoAntes.id)
                                    .arg(c.atendidoAntes.cuanto)
                                    .arg(c.atendidoDespues.cuanto));

            memAntes->setResaltarId(c.atendidoAntes.id);
            memDespues->setResaltarId(c.atendidoAntes.id);
        }

    }

    void abrirMemoriaAmpliada() {

        if (dlgMemoria) {
            dlgMemoria->show();
            dlgMemoria->raise();
            dlgMemoria->activateWindow();
            return;
        }

        QDialog* d = new QDialog(this);
        d->setAttribute(Qt::WA_DeleteOnClose);
        d->setWindowFlags(d->windowFlags() | Qt::WindowMaximizeButtonHint
                                           | Qt::WindowMinimizeButtonHint);
        d->setWindowTitle(T("Memoria ampliada - Equipo 13"));

        QRect pantalla = QGuiApplication::primaryScreen()->availableGeometry();
        d->resize(std::min(1300, pantalla.width() - 60), 520);

        QVBoxLayout* v = new QVBoxLayout(d);
        v->setContentsMargins(14, 12, 14, 12);
        v->setSpacing(8);

        v->addWidget(crearEtiqueta(T("Memoria principal ampliada"), "tituloPanel"));

        lblDlgResumen = crearEtiqueta("", "nota");
        lblDlgResumen->setTextFormat(Qt::RichText);
        v->addWidget(lblDlgResumen);

        memDetalle = new MemoriaDetalleWidget;

        QScrollArea* scroll = new QScrollArea;
        scroll->setObjectName("scrollMem");
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll->setWidget(memDetalle);
        v->addWidget(scroll, 1);

        QLabel* ley = crearEtiqueta(
            T("<span style='color:#4fb3f6'>■</span><span style='color:#b46cf5'>■</span> Proceso (en memoria) &nbsp;&nbsp; "
              "<span style='color:#6fe36a'>■</span> Hueco libre &nbsp;&nbsp; "
              "<span style='color:#ffffff'>□</span> Atiende Round Robin &nbsp;&nbsp;|&nbsp;&nbsp; "
              "Desliza la barra inferior para ver todos los bloques; #N es la posición del bloque."),
            "leyenda");
        ley->setTextFormat(Qt::RichText);
        v->addWidget(ley);

        QPushButton* cerrar = new QPushButton(T("Cerrar"));
        cerrar->setObjectName("accion");
        connect(cerrar, &QPushButton::clicked, d, &QDialog::close);
        v->addWidget(cerrar, 0, Qt::AlignRight);

        connect(d, &QObject::destroyed, this, [this]() {
            dlgMemoria = nullptr;
            memDetalle = nullptr;
            lblDlgResumen = nullptr;
        });

        dlgMemoria = d;
        refrescarMemoriaAmpliada();

        d->show();
    }

    void refrescarMemoriaAmpliada() {

        if (!dlgMemoria) {
            return;
        }

        memDetalle->setMemoriaTotal(sim.memoriaTotal);

        if (sim.historial.empty()) {
            memDetalle->setBloques({});
            memDetalle->setResaltarId(-1);
            lblDlgResumen->setText(T("—"));
            return;
        }

        const Ciclo& c = sim.historial.back();

        memDetalle->setBloques(sim.memoria);
        memDetalle->setResaltarId(c.atendio && !c.termino ? c.atendidoAntes.id : -1);

        int ocupada = 0, procesos = 0, huecos = 0;
        for (const auto& b : sim.memoria) {
            if (b.libre) {
                huecos++;
            } else {
                procesos++;
                ocupada += b.tamano;
            }
        }
        int libre = sim.memoriaTotal - ocupada;

        lblDlgResumen->setText(
            T("Ciclo <b>%1</b> &nbsp;|&nbsp; Memoria: <b>%2 KB</b> &nbsp;|&nbsp; "
              "Procesos: <b>%3</b> &nbsp;|&nbsp; Huecos: <b>%4</b> &nbsp;|&nbsp; "
              "Ocupada: <b>%5 KB</b> &nbsp;|&nbsp; Libre: <b>%6 KB</b>")
                .arg(c.numero).arg(sim.memoriaTotal).arg(procesos).arg(huecos)
                .arg(ocupada).arg(libre));
    }

    void mostrarRegistroAjuste(bool terminada) {

        if (sim.historial.empty()) {
            return;
        }

        QDialog* d = new QDialog(this);
        d->setAttribute(Qt::WA_DeleteOnClose);
        d->setWindowTitle(terminada ? T("Simulación detenida") : T("Registro del ajuste"));
        d->resize(760, 540);

        QVBoxLayout* v = new QVBoxLayout(d);

        QPlainTextEdit* texto = new QPlainTextEdit;
        texto->setReadOnly(true);
        texto->setPlainText(QString::fromUtf8(sim.textoFinal(terminada).c_str()));

        QFont mono("Consolas");
        mono.setStyleHint(QFont::Monospace);
        mono.setPointSize(10);
        texto->setFont(mono);

        QPushButton* cerrar = new QPushButton(T("Cerrar"));
        cerrar->setObjectName("accion");
        connect(cerrar, &QPushButton::clicked, d, &QDialog::close);

        v->addWidget(texto, 1);
        v->addWidget(cerrar, 0, Qt::AlignRight);

        d->show();
    }

    // Texto completo de la simulacion: configuracion, eventos de cada ciclo y resumen final.
    QString textoRegistroCompleto() const {

        QString s;

        s += T("SIMULADOR DE SISTEMAS OPERATIVOS - EQUIPO 13\n");
        s += T("Registro de la simulación\n\n");
        s += T("Algoritmo de ajuste: %1\n").arg(T(sim.nombreAjuste()));
        s += T("Memoria: %1 KB\n").arg(sim.memoriaTotal);
        s += T("Quantum del sistema: %1\n").arg(sim.quantum);
        s += T("Tamaño máximo de proceso: %1 KB\n").arg(sim.maxTamanoKB);
        s += T("Quantum máximo de proceso: %1\n\n").arg(sim.maxCuanto);

        for (const Ciclo& c : sim.historial) {

            s += T("CICLO %1\n").arg(c.numero);

            for (const QString& linea : lineasDelCiclo(c)) {
                s += "  " + linea + "\n";
            }

            s += "\n";
        }

        s += QString::fromUtf8(sim.textoFinal(!corriendo).c_str());

        return s;
    }

    // Escribe el registro en `ruta`: texto si termina en .txt, CSV en cualquier otro caso.
    bool guardarRegistro(const QString& ruta, QString* error) const {

        QByteArray datos;

        if (ruta.endsWith(".txt", Qt::CaseInsensitive)) {
            datos = textoRegistroCompleto().toUtf8();
        } else {
            datos = QByteArray::fromStdString(sim.registroCSV());
        }

        QFile archivo(ruta);

        if (!archivo.open(QIODevice::WriteOnly | QIODevice::Truncate)
            || archivo.write(datos) != datos.size()) {

            if (error) *error = archivo.errorString();
            return false;
        }

        return true;
    }

    void exportarRegistro() {

        if (sim.historial.empty()) {
            QMessageBox::information(this, T("Exportar registro"),
                                     T("Todavía no hay ciclos para exportar.\nInicie una simulación primero."));
            return;
        }

        const QString filtroCsv = T("Hoja de cálculo (*.csv)");
        const QString filtroTxt = T("Texto (*.txt)");
        QString filtro = filtroCsv;

        QString ruta = QFileDialog::getSaveFileName(
            this, T("Guardar registro de la simulación"),
            QDir::home().filePath("registro_simulacion.csv"),
            filtroCsv + ";;" + filtroTxt, &filtro);

        if (ruta.isEmpty()) {
            return;
        }

        if (QFileInfo(ruta).suffix().isEmpty()) {
            ruta += (filtro == filtroTxt) ? ".txt" : ".csv";
        }

        QString error;

        if (guardarRegistro(ruta, &error)) {
            QMessageBox::information(this, T("Registro guardado"),
                                     T("El registro se guardó en:\n%1").arg(QDir::toNativeSeparators(ruta)));
        } else {
            QMessageBox::warning(this, T("No se pudo guardar"),
                                 T("No se pudo guardar el archivo:\n%1\n\n%2")
                                     .arg(QDir::toNativeSeparators(ruta), error));
        }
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
