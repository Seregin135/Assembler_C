/* shell.h — командная оболочка (REPL: Read - Eval - Print - Loop) */
#ifndef SHELL_H
#define SHELL_H

#include "types.h"

void shell_run(u32 boot_drive);     /* бесконечный цикл, не возвращается */

#endif
