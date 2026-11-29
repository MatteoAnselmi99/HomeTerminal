# Boot script inside the signed FIT: bootargs, then bootm. The console is
# written as ttyS0: ${console} still says the obsolete ttyO0.
echo "=============================================="
echo "    HomeTerminal - BeagleBone Black - script-1 (FIT)"
echo "=============================================="

version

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

echo "---- Board info ----"
echo "board_name   : ${board_name}"
echo "board_rev    : ${board_rev}"
echo "board_serial : ${board_serial}"

if test "${board_rev}" = "00D0"; then
    echo "Revisione rilevata: D"
else
    echo "Revisione rilevata: ?"
fi

echo "---- Memoria ----"
bdinfo

echo "MAC address: ${ethaddr}"

echo "---- FIT image ----"
echo "FIT gia in memoria a: ${fit_addr_r}"

setenv mmcroot "/dev/mmcblk${devnum}p2 rw"
setenv bootargs "console=ttyS0,115200n8 root=${mmcroot} rootfstype=ext4 rootwait quiet ${optargs}"
echo "---- Bootargs ----"
echo "${bootargs}"

echo "=============================================="
echo " Avvio kernel da FIT image in corso..."
echo "=============================================="

bootm ${fit_addr_r}#conf-1

echo "ERRORE: bootm ha fallito, controlla i log sopra."
