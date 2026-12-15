#pragma once

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QString>
#include <QStringList>
#include <QToolTip>
#include <QWidget>

#include <functional>
#include <vector>

#include "logica_simulador.h"

static inline QString T(const char* s) {
    return QString::fromUtf8(s);
}

static inline QString textoQt(const Proceso& p) {
    return QString("[%1, %2, %3]").arg(p.id).arg(p.tamano).arg(p.cuanto);
}

static inline QColor colorProcesoAzul()    { return QColor("#4fb3f6"); }
static inline QColor colorProcesoMorado()  { return QColor("#b46cf5"); }
static inline QColor colorHueco()          { return QColor("#6fe36a"); }
static inline QColor colorProcesoNuevo()   { return QColor("#ffb04d"); }
static inline QColor colorHuecoElegido()   { return QColor("#ffe14d"); }

// Grande: memoria principal. Pequena: memoria completa en los detalles.
// Zoom: acercamiento de la zona ampliada.
enum class ModoMemoria { Grande, Pequena, Zoom };

class MemoriaWidget : public QWidget {
public:
    explicit MemoriaWidget(ModoMemoria modo, QWidget* padre = nullptr)
        : QWidget(padre), modo_(modo)
    {
        setMinimumHeight(alturaMinima());
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }

    void setBloques(const std::vector<Bloque>& b) { bloques_ = b; update(); }
    void setNuevoId(int id)            { nuevoId_ = id; update(); }
    void setHuecoSeleccionado(int i)   { huecoSel_ = i; update(); }
    void setResaltarId(int id)         { resaltarId_ = id; update(); }

    void setMarca(int desde, int hasta) { marcaDesde_ = desde; marcaHasta_ = hasta; update(); }

    QSize sizeHint() const override {
        return QSize(300, alturaMinima());
    }

    std::function<void()> alDobleClic;

protected:
    void mouseDoubleClickEvent(QMouseEvent* e) override {
        if (alDobleClic) {
            alDobleClic();
        } else {
            QWidget::mouseDoubleClickEvent(e);
        }
    }

    void paintEvent(QPaintEvent*) override {

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QRectF marco = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.setPen(QPen(modo_ == ModoMemoria::Zoom ? colorHuecoElegido() : QColor("#e8e6ff"), 1.5));
        p.setBrush(QColor("#0f0d2b"));
        p.drawRoundedRect(marco, 8, 8);

        std::vector<QRectF> rects = calcularRects();

        for (size_t i = 0; i < rects.size(); i++) {

            const Bloque& b = bloques_[i];
            const QRectF& r = rects[i];

            p.setPen(Qt::NoPen);
            p.setBrush(colorBloque(b));
            p.drawRoundedRect(r, 4, 4);

            dibujarDatos(p, b, r);

            if (!b.libre && b.proceso.id == resaltarId_) {
                p.setPen(QPen(QColor("#ffffff"), 2.5));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
            }

            if ((int)i == huecoSel_) {
                p.setPen(QPen(colorHuecoElegido(), 2.5, Qt::DashLine));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
            }
        }

        if (marcaDesde_ >= 0 && marcaHasta_ >= marcaDesde_ &&
            marcaHasta_ < (int)rects.size())
        {
            const QRectF& a = rects[marcaDesde_];
            const QRectF& b = rects[marcaHasta_];

            QRectF m(a.left() - 2, a.top() - 3,
                     b.right() - a.left() + 4, a.height() + 6);

            p.setPen(QPen(colorHuecoElegido(), 2.5));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(m, 5, 5);
        }
    }

    bool event(QEvent* e) override {

        if (e->type() == QEvent::ToolTip) {

            QHelpEvent* h = static_cast<QHelpEvent*>(e);
            std::vector<QRectF> rects = calcularRects();

            for (size_t i = 0; i < rects.size(); i++) {

                if (rects[i].contains(QPointF(h->pos()))) {

                    const Bloque& b = bloques_[i];
                    QString tip;

                    if (b.libre) {
                        tip = T("Hueco libre: %1 KB").arg(b.tamano);
                    } else {
                        tip = T("Proceso %1\nTamaño: %2 KB\nQuantum restante: %3")
                                  .arg(b.proceso.id)
                                  .arg(b.proceso.tamano)
                                  .arg(b.proceso.cuanto);
                    }

                    QToolTip::showText(h->globalPos(), tip, this);
                    return true;
                }
            }

            QToolTip::hideText();
            e->ignore();
            return true;
        }

        return QWidget::event(e);
    }

private:
    ModoMemoria modo_;
    int marcaDesde_ = -1;
    int marcaHasta_ = -1;

    void dibujarDatos(QPainter& p, const Bloque& b, const QRectF& r) const {

        QStringList lineas;

        if (b.libre) {
            lineas << T("Hueco") << QString("%1 KB").arg(b.tamano);
        } else {
            lineas << QString("P%1").arg(b.proceso.id)
                   << QString("%1 KB").arg(b.proceso.tamano)
                   << QString("q: %1").arg(b.proceso.cuanto);
        }

        QFont f = p.font();
        f.setPointSize(modo_ == ModoMemoria::Zoom ? 10 :
                       modo_ == ModoMemoria::Grande ? 9 : 8);
        f.setBold(true);
        p.setFont(f);
        QFontMetrics fm(f);

        const double margen = 3.0;
        double y = r.top() + 3;
        p.setPen(QColor("#14103a"));

        for (int k = 0; k < lineas.size(); k++) {

            bool cabeAlto = (y + fm.height() <= r.bottom() - 1);
            bool cabeAncho = (fm.horizontalAdvance(lineas[k]) <= r.width() - 2 * margen);

            if (!cabeAlto || !cabeAncho) {
                break;
            }

            p.drawText(QRectF(r.left() + margen, y, r.width() - 2 * margen, fm.height()),
                       Qt::AlignHCenter | Qt::AlignVCenter, lineas[k]);
            y += fm.height();
        }
    }

    int alturaMinima() const {
        if (modo_ == ModoMemoria::Grande) return 76;
        if (modo_ == ModoMemoria::Zoom) return 50;
        return 38;
    }

    std::vector<Bloque> bloques_;
    int nuevoId_ = -1;
    int huecoSel_ = -1;
    int resaltarId_ = -1;

    QColor colorBloque(const Bloque& b) const {

        if (b.libre) {
            return colorHueco();
        }

        if (b.proceso.id == nuevoId_) {
            return colorProcesoNuevo();
        }

        return (b.proceso.id % 2 == 1) ? colorProcesoAzul()
                                       : colorProcesoMorado();
    }

    std::vector<QRectF> calcularRects() const {

        std::vector<QRectF> rects;
        int n = (int)bloques_.size();

        if (n == 0) {
            return rects;
        }

        const double sep = 2.0;
        QRectF area = QRectF(rect()).adjusted(4, 4, -4, -4);

        double W = area.width() - sep * (n - 1);
        if (W < n) {
            W = n;
        }

        double minimo = 5.0;
        if (modo_ == ModoMemoria::Zoom) minimo = 18.0;
        if (minimo * n >= W) {
            minimo = 0;
        }

        std::vector<bool> fijo(n, false);
        std::vector<double> ancho(n, 0.0);

        for (int vuelta = 0; vuelta < n; vuelta++) {

            double restoW = W;
            double restoT = 0;

            for (int i = 0; i < n; i++) {
                if (fijo[i]) {
                    restoW -= minimo;
                } else {
                    restoT += bloques_[i].tamano;
                }
            }

            bool cambio = false;

            for (int i = 0; i < n; i++) {

                if (fijo[i]) {
                    ancho[i] = minimo;
                    continue;
                }

                ancho[i] = (restoT > 0) ? restoW * bloques_[i].tamano / restoT
                                        : 0;

                if (ancho[i] < minimo) {
                    fijo[i] = true;
                    ancho[i] = minimo;
                    cambio = true;
                }
            }

            if (!cambio) {
                break;
            }
        }

        double x = area.left();

        for (int i = 0; i < n; i++) {
            rects.push_back(QRectF(x, area.top(), ancho[i], area.height()));
            x += ancho[i] + sep;
        }

        return rects;
    }
};

// Memoria ampliada: cada bloque tiene un ancho minimo; si no caben en la
// ventana, el QScrollArea que lo contiene muestra la barra lateral.
class MemoriaDetalleWidget : public QWidget {
public:
    explicit MemoriaDetalleWidget(QWidget* padre = nullptr) : QWidget(padre) {
        setMinimumHeight(240);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setBloques(const std::vector<Bloque>& b) {
        bloques_ = b;

        int n = (int)bloques_.size();
        setMinimumWidth(n > 0 ? (int)(n * ANCHO_MIN + (n - 1) * SEP + 2 * MARGEN) : 0);

        update();
    }

    void setMemoriaTotal(int kb)   { memoriaTotal_ = kb; update(); }
    void setResaltarId(int id)     { resaltarId_ = id; update(); }

    QSize sizeHint() const override { return QSize(600, 260); }

protected:
    void paintEvent(QPaintEvent*) override {

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        p.fillRect(rect(), QColor("#0f0d2b"));

        if (bloques_.empty()) {
            p.setPen(QColor("#b9b3f0"));
            p.drawText(rect(), Qt::AlignCenter, T("Sin datos: inicia una simulación."));
            return;
        }

        std::vector<QRectF> rects = calcularRects();
        std::vector<int> dirs = direcciones();

        QFont fTitulo = font();
        fTitulo.setPointSize(12);
        fTitulo.setBold(true);

        QFont fTexto = font();
        fTexto.setPointSize(10);

        QFont fEtiqueta = font();
        fEtiqueta.setPointSize(9);
        fEtiqueta.setBold(true);

        for (size_t i = 0; i < rects.size(); i++) {

            const Bloque& b = bloques_[i];
            const QRectF& r = rects[i];

            p.setPen(Qt::NoPen);
            p.setBrush(colorBloque(b));
            p.drawRoundedRect(r, 8, 8);

            if (!b.libre && b.proceso.id == resaltarId_) {
                p.setPen(QPen(QColor("#ffffff"), 3));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(2, 2, -2, -2), 8, 8);
            }

            QRectF area = r.adjusted(10, 8, -10, -8);
            QColor tinta("#14103a");
            p.setPen(tinta);

            double y = area.top();

            auto linea = [&](const QFont& f, const QString& texto) {
                p.setFont(f);
                QFontMetrics fm(f);
                if (y + fm.height() > area.bottom() + 1) {
                    return;
                }
                p.drawText(QRectF(area.left(), y, area.width(), fm.height()),
                           Qt::AlignLeft | Qt::AlignVCenter,
                           fm.elidedText(texto, Qt::ElideRight, (int)area.width()));
                y += fm.height() + 4;
            };

            int ini = dirs[i];
            int fin = ini + b.tamano - 1;
            double pct = (memoriaTotal_ > 0) ? 100.0 * b.tamano / memoriaTotal_ : 0.0;

            linea(fEtiqueta, QString("#%1").arg(i));

            if (b.libre) {
                linea(fTitulo, T("Hueco libre"));
                linea(fTexto, T("Tamaño: %1 KB").arg(b.tamano));
                linea(fTexto, T("De la memoria: %1%").arg(pct, 0, 'f', 1));
                linea(fTexto, T("Dir: %1 – %2 KB").arg(ini).arg(fin));
            } else {
                linea(fTitulo, T("Proceso %1").arg(b.proceso.id));
                linea(fTexto, T("Tamaño: %1 KB").arg(b.proceso.tamano));
                linea(fTexto, T("Quantum restante: %1").arg(b.proceso.cuanto));
                linea(fTexto, T("De la memoria: %1%").arg(pct, 0, 'f', 1));
                linea(fTexto, T("Dir: %1 – %2 KB").arg(ini).arg(fin));
                linea(fTexto, textoQt(b.proceso));
            }
        }
    }

    bool event(QEvent* e) override {

        if (e->type() == QEvent::ToolTip) {

            QHelpEvent* h = static_cast<QHelpEvent*>(e);
            std::vector<QRectF> rects = calcularRects();
            std::vector<int> dirs = direcciones();

            for (size_t i = 0; i < rects.size(); i++) {

                if (rects[i].contains(QPointF(h->pos()))) {

                    const Bloque& b = bloques_[i];
                    int ini = dirs[i];
                    int fin = ini + b.tamano - 1;
                    QString tip;

                    if (b.libre) {
                        tip = T("Bloque #%1: hueco libre\nTamaño: %2 KB\nDirección: %3 – %4 KB")
                                  .arg(i).arg(b.tamano).arg(ini).arg(fin);
                    } else {
                        tip = T("Bloque #%1: proceso %2\nTamaño: %3 KB\nQuantum restante: %4\nDirección: %5 – %6 KB")
                                  .arg(i).arg(b.proceso.id).arg(b.proceso.tamano)
                                  .arg(b.proceso.cuanto).arg(ini).arg(fin);
                    }

                    QToolTip::showText(h->globalPos(), tip, this);
                    return true;
                }
            }

            QToolTip::hideText();
            e->ignore();
            return true;
        }

        return QWidget::event(e);
    }

private:
    static constexpr double ANCHO_MIN = 170.0;
    static constexpr double SEP = 4.0;
    static constexpr double MARGEN = 8.0;
    static constexpr double ALTO_MAX = 340.0;

    std::vector<Bloque> bloques_;
    int memoriaTotal_ = 0;
    int resaltarId_ = -1;

    QColor colorBloque(const Bloque& b) const {

        if (b.libre) {
            return colorHueco();
        }

        return (b.proceso.id % 2 == 1) ? colorProcesoAzul()
                                       : colorProcesoMorado();
    }

    std::vector<int> direcciones() const {

        std::vector<int> d;
        int dir = 0;

        for (const auto& b : bloques_) {
            d.push_back(dir);
            dir += b.tamano;
        }

        return d;
    }

    std::vector<QRectF> calcularRects() const {

        std::vector<QRectF> rects;
        int n = (int)bloques_.size();

        if (n == 0) {
            return rects;
        }

        double W = width() - 2 * MARGEN - SEP * (n - 1);
        if (W < n * ANCHO_MIN) {
            W = n * ANCHO_MIN;
        }

        std::vector<bool> fijo(n, false);
        std::vector<double> ancho(n, 0.0);

        for (int vuelta = 0; vuelta < n; vuelta++) {

            double restoW = W;
            double restoT = 0;

            for (int i = 0; i < n; i++) {
                if (fijo[i]) {
                    restoW -= ANCHO_MIN;
                } else {
                    restoT += bloques_[i].tamano;
                }
            }

            bool cambio = false;

            for (int i = 0; i < n; i++) {

                if (fijo[i]) {
                    ancho[i] = ANCHO_MIN;
                    continue;
                }

                ancho[i] = (restoT > 0) ? restoW * bloques_[i].tamano / restoT : 0;

                if (ancho[i] < ANCHO_MIN) {
                    fijo[i] = true;
                    ancho[i] = ANCHO_MIN;
                    cambio = true;
                }
            }

            if (!cambio) {
                break;
            }
        }

        double alto = std::min((double)height() - 2 * MARGEN, ALTO_MAX);
        double x = MARGEN;

        for (int i = 0; i < n; i++) {
            rects.push_back(QRectF(x, MARGEN, ancho[i], alto));
            x += ancho[i] + SEP;
        }

        return rects;
    }
};

class ColaWidget : public QWidget {
public:
    explicit ColaWidget(QWidget* padre = nullptr) : QWidget(padre) {
        setMinimumHeight(34);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setCola(const std::vector<Proceso>& c) {

        cola_ = c;

        QString tip;
        for (const auto& p : cola_) {
            tip += textoQt(p) + "  ";
        }
        setToolTip(tip.trimmed());

        update();
    }

    QSize sizeHint() const override {
        return QSize(300, 34);
    }

protected:
    void paintEvent(QPaintEvent*) override {

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QFont f = font();
        f.setPointSize(10);
        p.setFont(f);
        QFontMetrics fm(f);

        if (cola_.empty()) {
            p.setPen(QColor("#b9b3f0"));
            p.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft, T("vacía"));
            return;
        }

        const double sep = 8.0;
        const double alto = height() - 4.0;
        double x = 0;

        for (size_t i = 0; i < cola_.size(); i++) {

            int restan = (int)(cola_.size() - i);
            QString txt = textoQt(cola_[i]);

            double w = fm.horizontalAdvance(txt) + 20;
            double wMas = fm.horizontalAdvance(QString("+%1").arg(restan - 1)) + 20;

            bool cabe = (restan == 1) ? (x + w <= width())
                                      : (x + w + sep + wMas <= width());

            if (!cabe) {
                dibujarFicha(p, QRectF(x, 2, wMas + 6, alto),
                             QString("+%1").arg(restan), false);
                break;
            }

            dibujarFicha(p, QRectF(x, 2, w, alto), txt, i == 0);
            x += w + sep;
        }
    }

private:
    std::vector<Proceso> cola_;

    static void dibujarFicha(QPainter& p, const QRectF& r,
                             const QString& txt, bool primero)
    {
        p.setPen(QPen(primero ? QColor("#8f7cff") : QColor("#5d52b8"), 1.5));
        p.setBrush(QColor("#1a1647"));
        p.drawRoundedRect(r, 6, 6);

        p.setPen(QColor("#ffffff"));
        p.drawText(r, Qt::AlignCenter, txt);
    }
};
