# SkipList

## 文件结构
* `src/structure.hpp`: 三种数据结构（SkipList, AVL, RBTree）的核心实现。
* `src/main.cpp`: 测试入口，负责生成随机数据、预热 CPU 和计时。
* `scripts/run_benchmark.py`: Python 脚本，负责批量跑测试、解析数据并画图。
* `CMakeLists.txt`: 编译配置文件。

## 如何运行
确保你装了 `cmake`, `g++` 和 `python3` (带 matplotlib, numpy)。

### 第一步：编译 C++ 代码

```bash
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

### 第二步：跑自动化测试
编译好后，`benchmark` 可执行文件会在 `build/` 目录下。
现在需要运行 Python 脚本。无论你在哪个目录下，脚本都会自动找到可执行文件。

**如果你还在 build 目录下：**
```bash
python3 ../scripts/run_benchmark.py
```

**如果你回到了项目根目录：**
```bash
python3 scripts/run_benchmark.py
```

脚本跑完后，会生成一张 `benchmark_result.png`.