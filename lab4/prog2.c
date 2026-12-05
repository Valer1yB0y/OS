#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef float (*sin_integral_fn)(float, float, float);
typedef char *(*convert_fn)(int);

static void *handle = NULL;
static sin_integral_fn sin_integral = NULL;
static convert_fn convert = NULL;

static int load(const char *path) {
void *h = dlopen(path, RTLD_LAZY);
if (!h) {
fprintf(stderr, "dlopen(%s): %s\n", path, dlerror());
return -1;
}
sin_integral_fn f1 = (sin_integral_fn)dlsym(h, "sin_integral");
convert_fn f2 = (convert_fn)dlsym(h, "convert");
if (!f1 || !f2) {
fprintf(stderr, "dlsym: %s\n", dlerror());
dlclose(h);
return -1;
}
if (handle) dlclose(handle);
handle = h;
sin_integral = f1;
convert = f2;
return 0;
}

int main(int argc, char **argv) {
if (argc != 3) {
fprintf(stderr, "Использование: %s <библиотека1> <библиотека2>\n"
"Пример: %s ./libfirst.so ./libsecond.so\n", argv[0], argv[0]);
return 1;
}
const char *libs[2] = { argv[1], argv[2] };
int cur = 0;
if (load(libs[cur]) != 0) return 1;

printf("Программа №2 (загрузка при исполнении)\n");
printf("Команды: 0 (переключить реализацию) | 1 a b e | 2 x\n");
printf("Текущая библиотека: %s\n", libs[cur]);

char line[256];
while (fgets(line, sizeof(line), stdin)) {
int cmd, pos = 0;
if (sscanf(line, "%d%n", &cmd, &pos) < 1) {
if (line[0] != '\n') printf("Ошибка: неверная команда\n");
continue;
}
if (cmd == 0) {
int next = 1 - cur;
if (load(libs[next]) == 0) {
cur = next;
printf("Переключено на реализацию: %s\n", libs[cur]);
} else {
printf("Не удалось переключиться, остаётся: %s\n", libs[cur]);
}
} else if (cmd == 1) {
float a, b, e;
if (sscanf(line + pos, "%f %f %f", &a, &b, &e) != 3 || e <= 0.0f) {
printf("Ошибка: формат «1 a b e», e > 0\n");
continue;
}
printf("%.6f\n", sin_integral(a, b, e));
} else if (cmd == 2) {
int x;
if (sscanf(line + pos, "%d", &x) != 1) {
printf("Ошибка: формат «2 x»\n");
continue;
}
char *s = convert(x);
printf("%s\n", s);
free(s);
} else {
printf("Ошибка: неизвестная команда %d\n", cmd);
}
}
if (handle) dlclose(handle);
return 0;
}
