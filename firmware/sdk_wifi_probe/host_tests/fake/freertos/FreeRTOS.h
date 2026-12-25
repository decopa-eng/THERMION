#pragma once
struct portMUX_TYPE { bool held{}; };
#define portMUX_INITIALIZER_UNLOCKED {}
void fake_enter(portMUX_TYPE*);
void fake_exit(portMUX_TYPE*);
#define portENTER_CRITICAL(lock) fake_enter(lock)
#define portEXIT_CRITICAL(lock) fake_exit(lock)
