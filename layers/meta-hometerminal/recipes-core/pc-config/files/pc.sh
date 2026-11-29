# HomeTerminal - profilo della shell per la modalita' PC.
# Letto dalle shell di login (seriale, SSH, tmux) tramite /etc/profile.

# La lingua sta in /etc/locale.conf (italiano), lo stesso file che
# legge systemd e che scrive "localectl set-locale". Qui lo si carica
# per le shell che non lo ricevono gia' dall'ambiente: SSH via dropbear,
# per esempio. Se mancasse, C.UTF-8 (compilato dentro glibc) tiene
# almeno l'UTF-8: senza, ranger e nvim mostrano i nomi accentati come
# sequenze di byte.
if [ -z "$LANG" ] && [ -r /etc/locale.conf ]; then
    set -a
    . /etc/locale.conf
    set +a
fi
if [ -z "$LANG" ]; then
    export LANG=C.UTF-8
fi

export EDITOR=nvim
export VISUAL=nvim
export PAGER=less
export LESS=-R

if [ -n "$BASH_VERSION" ]; then
    alias ls='ls --color=auto'
    alias ll='ls -lh'
    alias la='ls -lAh'
    alias grep='grep --color=auto'
    alias vi='nvim'
    alias vim='nvim'
    # torna al menu sul display (dalla modalita' PC chiude anche questa
    # sessione, se e' quella del display)
    alias menu='modalita menu'
fi
