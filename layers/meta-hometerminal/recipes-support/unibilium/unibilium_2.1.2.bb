SUMMARY = "unibilium - libreria per leggere il database terminfo"
DESCRIPTION = "La usa neovim per sapere cosa sa fare il terminale \
(colori, tasti, cursore). Fork mantenuto dal progetto neovim."
HOMEPAGE = "https://github.com/neovim/unibilium"
SECTION = "libs"
LICENSE = "LGPL-3.0-or-later"
LIC_FILES_CHKSUM = "file://LICENSE;md5=e0ddf7854ece91b3b6c9c861bb35ac31 \
                    file://LGPLv3;md5=6a6a8e020838b23406c81b19c1d46df6"

SRC_URI = "git://github.com/neovim/unibilium.git;protocol=https;nobranch=1;tag=v${PV}"
SRCREV = "bfcb0350129dd76893bc90399cf37c45812268a2"

inherit cmake

# Il CMakeLists di upstream produce solo la libreria STATICA (e' cosi'
# che la usa neovim, che la incorpora nel suo eseguibile): il pacchetto
# principale resta vuoto e la libreria finisce in unibilium-staticdev.
# Nessun pacchetto la installa sulla scheda, e non serve.
#
# Il CMakeLists chiede a ncurses*-config dove stanno i terminfo, ma
# durante il cross-compile risponderebbe l'ncurses dell'host (o
# nessuno). Le cartelle si dichiarano: sono quelle dove ncurses di
# openembedded-core installa i terminfo sulla scheda.
EXTRA_OECMAKE = "-DTERMINFO_DIRS=${sysconfdir}/terminfo:${datadir}/terminfo"

ALLOW_EMPTY:${PN} = "1"
