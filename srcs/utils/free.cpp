#include <cstdlib>

/**
 * @brief Frees a NULL-terminated argv-style array.
 *
 * Releases each dynamically allocated string stored in the array using
 * std::free, then deallocates the array itself using delete[].
 * If the given pointer is NULL, the function does nothing.
 *
 * @param argv NULL-terminated array of C strings to free.
 */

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
