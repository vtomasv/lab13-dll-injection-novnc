# ~/.bashrc for hunter user — Lab 13 DLL Injection
# MAR404 — Cacería de Amenazas (Threat Hunter)

# If not running interactively, don't do anything
case $- in
    *i*) ;;
      *) return;;
esac

# History settings
HISTCONTROL=ignoreboth
shopt -s histappend
HISTSIZE=1000
HISTFILESIZE=2000

# Check window size
shopt -s checkwinsize

# Color prompt
PS1='\[\033[1;31m\]🔍 hunter\[\033[0m\]@\[\033[1;36m\]threat-lab\[\033[0m\]:\[\033[1;33m\]\w\[\033[0m\]\$ '

# Aliases útiles para el lab
alias ll='ls -alF --color=auto'
alias la='ls -A --color=auto'
alias l='ls -CF --color=auto'
alias grep='grep --color=auto'

# Aliases de laboratorio
alias labs='cd /home/hunter/labs && ls -la'
alias lab1='cd /home/hunter/labs/01-reflective-dll'
alias lab2='cd /home/hunter/labs/02-dll-sideloading'
alias lab3='cd /home/hunter/labs/03-module-stomping'
alias lab4='cd /home/hunter/labs/04-trojans-memory'
alias lab5='cd /home/hunter/labs/05-edr-direct-syscalls'
alias lab6='cd /home/hunter/labs/06-edr-unhooking-sleep'
alias menu='/home/hunter/scripts/run_all_labs.sh'
alias visual='/home/hunter/scripts/visual_demo.sh'

# Aliases de herramientas de análisis
alias maps='cat /proc/self/maps'
alias rwx-regions='cat /proc/self/maps | grep rwx'
alias scan-yara='yara /home/hunter/tools/yara_rules/dll_injection.yar'

# Show welcome on first terminal
if [ -z "$LAB_WELCOME_SHOWN" ]; then
    export LAB_WELCOME_SHOWN=1
    source /home/hunter/assets/welcome.sh
fi
