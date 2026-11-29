#============================================================
# boot.cmd - script "script-1" EMBEDDED nel FIT image
# Progetto: HomeTerminal
# U-Boot: fork TI u-boot-bb.org (schema "distro boot")
#
# Questo script viene incluso come nodo "script-1" dentro custom.itb
# (vedi hometerminal.its) insieme a kernel (zImage) e device tree
# (HOMETERMINAL_DTB_NAME, per la Rev D am335x-boneblack-revd.dtb), tutti
# coperti dalla stessa firma. Lo lancia
# il boot.scr esterno (boot-entry.cmd) con:
#   source ${fit_addr_r}#conf-1
# dopo aver caricato custom.itb in memoria a ${fit_addr_r}.
#
# Kernel e device tree sono GIA' nello stesso FIT in memoria: niente
# "load" per zImage/dtb, e il boot finale si fa con
# "bootm ${fit_addr_r}" invece di "bootz".
#
# A questo punto dello script sono GIA' impostate da U-Boot:
#   devtype, devnum      -> media di boot: mmc, devnum 0=microSD 1=eMMC
#   distro_bootpart       -> partizione FAT di boot trovata
#   console               -> impostato da 'init_console' (ttyO0,115200n8),
#                            NON usato: nei bootargs ttyS0 (sotto)
#   board_name/board_rev/board_serial -> letti dall'EEPROM I2C
#   fit_addr_r            -> impostato dal boot.scr esterno
#
# NIENTE APOSTROFI DENTRO LE STRINGHE FRA VIRGOLETTE e niente caratteri
# non-ASCII: il parser hush vecchio li tratta come apertura di stringa
# (il perche' esteso sta in boot-entry.cmd).
# ============================================================

echo "=============================================="
echo "    HomeTerminal - BeagleBone Black - script-1 (FIT)"
echo "=============================================="

version

# ---- Device di boot: microSD (mmc0) o eMMC (mmc1) ----
if test "${devnum}" = "0"; then
    setenv boot_media "microSD (mmc 0)"
else
    setenv boot_media "eMMC (mmc 1)"
fi
echo "Boot media       : ${boot_media}"
echo "devtype:devnum   : ${devtype}:${devnum}"
echo "Boot partition   : ${distro_bootpart}"

mmc dev ${devnum}
mmc part

# ---- Info scheda (gia' lette dall'EEPROM da U-Boot) ----
echo "---- Board info ----"
echo "board_name   : ${board_name}"
echo "board_rev    : ${board_rev}"
echo "board_serial : ${board_serial}"

if test "${board_rev}" = "00D0"; then
    echo "Revisione rilevata: D"
else
    echo "Revisione rilevata: ?"
fi

# ---- Memoria ----
echo "---- Memoria ----"
bdinfo

# ---- Rete ----
echo "MAC address: ${ethaddr}"

echo "---- FIT image ----"
echo "FIT gia in memoria a: ${fit_addr_r}"

# ---- Bootargs ----
# La scelta del rootfs sta qui, dentro il FIT firmato, e non nello
# script esterno: lo script esterno vive su una FAT riscrivibile, e se
# costruisse lui "root=" chi ha la microSD potrebbe far avviare il
# kernel autentico su un rootfs preparato apposta.
#
# GPT, numerazione consecutiva: boot e' p1, rootfs e' p2.
setenv mmcroot "/dev/mmcblk${devnum}p2 rw"
#
# quiet: sulla seriale solo avvisi ed errori del kernel (dmesg li ha
# tutti). A 115200 baud il log completo rallenta il boot di oltre 2 s.
# Per un boot con tutti i messaggi, dal prompt di U-Boot:
#   setenv optargs loglevel=8; boot
# (loglevel dopo quiet vince su quiet). Durante il kernel il display
# resta nero fino a psplash, niente logo (vedi la wiki, 04-boot). Fino al
# 2026-10-25 qui c erano anche fbcon=logo-pos:center e video=HDMI-A-1:e,
# che servivano solo al logo.
# console: ttyS0 scritto qui, non ${console} di U-Boot (ttyO0, il nome
# del vecchio driver omap-serial): il kernel 6.12 lo sostituiva da se
# con un avviso a ogni avvio ("Your console=ttyO0 has been replaced by
# ttyS0").
setenv bootargs "console=ttyS0,115200n8 root=${mmcroot} rootfstype=ext4 rootwait quiet ${optargs}"
echo "---- Bootargs ----"
echo "${bootargs}"

echo "=============================================="
echo " Avvio kernel da FIT image in corso..."
echo "=============================================="

bootm ${fit_addr_r}#conf-1

echo "ERRORE: bootm ha fallito, controlla i log sopra."
