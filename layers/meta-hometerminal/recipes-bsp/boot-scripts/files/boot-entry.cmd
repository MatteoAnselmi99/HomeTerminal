# Script esterno: carica il FIT firmato e gli passa la parola.
#
# E' compilato in boot.scr e sta nella partizione FAT di boot. U-Boot
# lo trova con distro_bootcmd.
#
# ---------------------------------------------------------------------
# COSA E' FIRMATO E COSA NO, PERCHE' CONTA
#
# QUESTO script NON e' firmato: sta su una FAT che chiunque abbia la
# microSD puo' riscrivere. Quello che carica invece si': custom.itb
# contiene kernel, device tree e lo script interno, tutti coperti dalla
# stessa firma RSA, e bootm la verifica prima di avviare.
#
# Per questo qui NON si costruiscono i bootargs: li costruisce lo script
# firmato dentro il FIT. Cosi' anche "root=" e' coperto dalla firma, e
# non si puo' dirottare il kernel autentico su un rootfs preparato
# apposta.
# ---------------------------------------------------------------------

# ---------------------------------------------------------------------
# ATTENZIONE: fit_addr_r NON ESISTE NELL'AMBIENTE DI QUESTA SCHEDA: VA CREATO QUI.
#
# L'ambiente compilato dentro u-boot-bb.org ha kernel_addr_r,
# fdt_addr_r, scriptaddr, loadaddr, ramdisk_addr_r - non fit_addr_r.
# Senza questa riga "load" gira SENZA l'argomento indirizzo e abortisce.
#
# DEVE ESSERE kernel_addr_r (0x82000000), NON scriptaddr. scriptaddr
# vale 0x80000000 ed e' dove U-Boot ha gia' caricato QUESTO script; il
# kernel dentro il FIT ha load = <0x80008000>, quindi con il FIT li'
# sotto bootm si sovrascriverebbe da solo mentre copia il kernel:
#     ERROR: new format image overwritten - must RESET the board
# La seconda riga e' la rete di sicurezza per il caso in cui anche
# kernel_addr_r sparisse.
# ---------------------------------------------------------------------
setenv fit_addr_r ${kernel_addr_r}
test -n "${fit_addr_r}" || setenv fit_addr_r 0x82000000

# distro_bootpart e' la FAT in cui U-Boot ha trovato questo script.
# C'e' una sola FAT di boot (p1): il default copre il caso in cui la
# variabile non fosse impostata.
test -n "${distro_bootpart}" || setenv distro_bootpart 1

# ---------------------------------------------------------------------
# ATTENZIONE: NIENTE APOSTROFI DENTRO LE STRINGHE FRA VIRGOLETTE, E
# NIENTE CARATTERI NON-ASCII IN TUTTO IL FILE.
#
# U-Boot qui usa il parser hush VECCHIO (CONFIG_HUSH_OLD_PARSER=y), che
# tratta l'apostrofo come apertura di stringa ANCHE quando si trova
# dentro una stringa gia' aperta con le virgolette doppie. Da li' in poi
# si mangia tutto fino all'apostrofo successivo, il blocco if/fi resta
# spaiato, e sulla seriale si legge "syntax error", "data abort" e un
# reset. Nei COMMENTI l'apostrofo va bene: la riga di commento viene
# saltata prima che il parser guardi il carattere.
#
# ---------------------------------------------------------------------
# L'ESITO DI "load" VA CONTROLLATO PRIMA DI FARE "source".
#
# "source" senza un indirizzo valido non si ferma: ricade su $loadaddr
# ed esegue quello che trova in memoria. Ne esce un fallimento muto
# seguito dal fallback su un altro dispositivo di boot, molto piu'
# difficile da leggere di un messaggio d'errore.
# ---------------------------------------------------------------------
echo "carico custom.itb da mmc ${devnum}:${distro_bootpart}"
if load mmc ${devnum}:${distro_bootpart} ${fit_addr_r} custom.itb; then
  # Esegue lo script FIRMATO dentro il FIT, che costruisce i bootargs e
  # chiama bootm. Da qui in poi comanda codice coperto dalla firma.
  source ${fit_addr_r}#conf-1
  # Ci si arriva solo se bootm NON ha avviato il kernel: firma non
  # valida, conf-1 assente, o immagine troncata.
  echo "ERRORE: custom.itb caricato ma bootm non ha avviato il kernel"
else
  echo "ERRORE: custom.itb non caricabile da mmc ${devnum}:${distro_bootpart}"
fi
