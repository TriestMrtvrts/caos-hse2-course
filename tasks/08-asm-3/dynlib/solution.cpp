#include <dlfcn.h>
#include <iomanip>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        return 1;
    }

    const char* func_name = argv[1];

    void* handle = dlopen("libm.so.6", RTLD_LAZY);
    if (!handle) {
        return 1;
    }

    void* sym = dlsym(handle, func_name);
    if (!sym) {
        dlclose(handle);
        return 1;
    }

    double (*f)(double) = reinterpret_cast<double (*)(double)>(sym);

    std::cin.sync_with_stdio(false);

    double x;
    std::cout << std::setprecision(10);

    while (std::cin >> x) {
        double y = f(x);
        std::cout << y << '\n';
    }

    dlclose(handle);
    return 0;
}