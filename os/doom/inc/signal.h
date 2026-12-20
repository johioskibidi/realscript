#define SIGINT 2
#define SIGQUIT 3
#define signal(a,b) ((void)0)
#define SIG_IGN ((void(*)(int))0)
#define SIG_DFL ((void(*)(int))0)
