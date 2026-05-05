#include <cstdlib>

void freeArgv(char **argv)
{
    int i = 0;

    if (!argv) return ;

    while (argv[i])
    {
        std::free(argv[i]);
        ++i;
    }

    delete[] argv;
}
