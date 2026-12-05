#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "contracts.h"

int main(void) {
char line[256];
printf("Программа №1 (линковка при компиляции)\n");
printf("Команды: 1 a b e | 2 x | 0 (не поддерживается)\n");
while (fgets(line, sizeof(line), stdin)) {
int cmd;
int pos = 0;
if (sscanf(line, "%d%n", &cmd, &pos) < 1) {
if (line[0] != '\n') printf("Ошибка: неверная команда\n");
continue;
}
if (cmd == 0) {
printf("Переключение реализаций в программе №1 не предусмотрено\n");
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
return 0;
}
