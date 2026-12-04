#ifndef PANIC_H_
#define PANIC_H_

__attribute__((noreturn)) void kpanic(const char* msg);
__attribute__((noreturn)) void kpanic_end(virt_addr_t* fp);

#endif