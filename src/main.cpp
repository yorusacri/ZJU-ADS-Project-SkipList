#include "structure.hpp"
#include <chrono>
#include <iomanip>

using namespace std;
using namespace std::chrono;

int main(int argc, char* argv[]) {
    // 默认跑 10万 数据，默认测跳表
    int dataSize = 100000;
    string type = "skiplist";

    // 解析命令行参数，方便脚本自动化调用
    // 用法: ./benchmark -n 500000 -t avl
    for (int i = 1; i < argc; ++i) {
        if (string(argv[i]) == "-n" && i + 1 < argc) dataSize = stoi(argv[++i]);
        if (string(argv[i]) == "-t" && i + 1 < argc) type = argv[++i];
    }

    // 工厂模式：根据参数创建对应的数据结构
    DataStructure* ds = nullptr;
    if (type == "skiplist") ds = new SkipList(dataSize); // 跳表需要传容量(为了 reserve)
    else if (type == "avl") ds = new AVLTree();
    else ds = new RBTree();

    // 随机数准备：固定种子 12345，保证每次跑出来的结果（运气）是一样的，公平对比
    mt19937 rng(12345);
    uniform_int_distribution<int> dist(0, dataSize * 10);

    // 1. 插入阶段
    vector<int> data(dataSize);
    for(int i=0; i<dataSize; ++i) {
        data[i] = dist(rng);
        ds->insert(data[i]);
    }

    // 2. 准备查询数据
    // 强制查询 20万次，样本大一点，误差就小一点
    int queryCount = 200000;
    vector<int> queries(queryCount);
    for(int i=0; i<queryCount; ++i) {
        // 在已有的数据里随机挑一个查，模拟 Cache Hit 的情况
        queries[i] = data[dist(rng) % dataSize];
    }

    // 3. 预热 Warm-up
    // 刚开始跑的时候，CPU 可能还在省电模式，缓存也是凉的。
    // 先空跑几千次，让 CPU 缓存热起来，这样后面计时才准！
    for(int i=0; i<5000; ++i) ds->search(queries[i]);

    // 4. 正式计时 (Start Benchmark)
    auto start = high_resolution_clock::now();
    
    // volatile 是为了防止编译器优化。
    // 如果不加这个，编译器发现 hits 变量算完没用到，可能会直接把整个循环删掉
    volatile int hits = 0;
    for(int x : queries) {
        if (ds->search(x)) hits++;
    }

    auto end = high_resolution_clock::now();

    // 5. 计算平均耗时 (纳秒)
    double avgNs = (double)duration_cast<nanoseconds>(end - start).count() / queryCount;

    // 按照特定格式输出，方便 Python 脚本用正则表达式抓取数据
    cout << fixed << setprecision(3);
    cout << "TYPE=" << type << " DATA_SIZE=" << dataSize << " AVG_TIME_NS=" << avgNs << endl;

    delete ds;
    return 0;
}