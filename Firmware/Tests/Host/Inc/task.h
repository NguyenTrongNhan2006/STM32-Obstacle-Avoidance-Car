#ifndef TEST_TASK_H
#define TEST_TASK_H
/* Host stub: critical section chi dem lan vao/ra de test kiem tra can bang. */
extern int test_critical_depth;
extern int test_critical_entries;
#define taskENTER_CRITICAL() do { ++test_critical_depth; ++test_critical_entries; } while (0)
#define taskEXIT_CRITICAL() do { --test_critical_depth; } while (0)
#endif
