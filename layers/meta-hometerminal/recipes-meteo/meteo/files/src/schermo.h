/* Full-screen window on /dev/fb0 with clean shutdown. */

#ifndef SCHERMO_H
#define SCHERMO_H

#include <QPainter>
#include <QRasterWindow>

int schermo_prepara(bool pc);

void schermo_segnali();

class Schermo : public QRasterWindow {
public:
    virtual void disegna(QPainter &p) = 0;
    bool salva(const char *file);

protected:
    void paintEvent(QPaintEvent *e) override;
};

#endif
