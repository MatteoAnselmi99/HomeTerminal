# Entry script (boot.scr, unsigned): loads custom.itb and runs its signed
# script. U-Boot scripts: ASCII only, no apostrophes inside strings.
setenv fit_addr_r ${kernel_addr_r}
test -n "${fit_addr_r}" || setenv fit_addr_r 0x82000000

test -n "${distro_bootpart}" || setenv distro_bootpart 1

echo "carico custom.itb da mmc ${devnum}:${distro_bootpart}"
if load mmc ${devnum}:${distro_bootpart} ${fit_addr_r} custom.itb; then
  source ${fit_addr_r}#conf-1
  echo "ERRORE: custom.itb caricato ma bootm non ha avviato il kernel"
else
  echo "ERRORE: custom.itb non caricabile da mmc ${devnum}:${distro_bootpart}"
fi
