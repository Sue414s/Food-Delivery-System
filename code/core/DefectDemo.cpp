#include <cstddef>

// 实验四：缺陷演示模块的修复后版本。
// 分析阶段曾在此处临时植入 NULL 解引用、double free 和内存泄漏，
// 修复后保留安全实现，主要用于报告中的前后对照。
int demoNullDeref(bool trigger)
{
    int value = 0;
    int *p = &value;
    if (trigger) {
        return *p;
    }
    return 0;
}

int demoDoubleFree()
{
    int *p = new int(1);
    delete p;
    return 0;
}

int demoMemoryLeak()
{
    int *p = new int[16];
    for (int i = 0; i < 16; ++i) {
        p[i] = i;
    }
    const int result = p[0];
    delete[] p;
    return result;
}
