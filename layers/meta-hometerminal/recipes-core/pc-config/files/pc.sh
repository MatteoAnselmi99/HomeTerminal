# Shell profile of PC mode: editor, pager, colours and aliases.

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
    alias menu='modalita menu'
fi
