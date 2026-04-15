import subprocess
import re
import matplotlib.pyplot as plt
import numpy as np
import sys
import os

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))

EXECUTABLE_PATH = os.path.join(SCRIPT_DIR, "..", "build", "benchmark")

if os.name == 'nt':
    EXECUTABLE_PATH += ".exe"

DATA_SIZES = np.geomspace(50000, 2000000, num=15, dtype=int)

def check_executable():
    if not os.path.exists(EXECUTABLE_PATH):
        print(f"Error: 找不到 C++ 可执行文件！")
        print(f"我在找这个路径: {EXECUTABLE_PATH}")
        print("请先去 build 目录执行 cmake 和 make 吧！")
        sys.exit(1)
    print(f"成功定位可执行文件: {EXECUTABLE_PATH}")

def run_single_test(struct_type, size):
    best_time = float('inf')
    
    for i in range(3):
        try:
            cmd = [EXECUTABLE_PATH, "-t", struct_type, "-n", str(size)]
            
            result = subprocess.run(cmd, stdout=subprocess.PIPE, text=True, check=True)
            
            match = re.search(r"AVG_TIME_NS=([\d\.]+)", result.stdout)
            if match:
                t = float(match.group(1))
                if t < best_time: best_time = t
                
        except Exception as e:
            print(f"第 {i+1} 次运行出错: {e}")
            return None
            
    return best_time if best_time != float('inf') else None

def main():
    check_executable()

    results = {
        'skiplist': {'x': [], 'y': []},
        'avl':      {'x': [], 'y': []},
        'rbtree':   {'x': [], 'y': []}
    }

    print(f"\n{'Type':<10} | {'Size':<10} | {'Time (ns)':<10}")
    print("-" * 35)

    for size in DATA_SIZES:
        for stype in ['skiplist', 'avl', 'rbtree']:
            time_ns = run_single_test(stype, size)
            
            if time_ns:
                results[stype]['x'].append(size)
                results[stype]['y'].append(time_ns)
                print(f"{stype:<10} | {size:<10} | {time_ns:<10.2f}")

    print("\n正在生成图表，稍等...")
    plt.figure(figsize=(10, 6))

    styles = {
        'skiplist': {'c': 'blue',  'm': 'o', 'lbl': 'SkipList (Memory Pool)'},
        'avl':      {'c': 'green', 'm': 's', 'lbl': 'AVL Tree'},
        'rbtree':   {'c': 'red',   'm': '^', 'lbl': 'std::set (RBTree)'}
    }

    for stype, data in results.items():
        if not data['x']: continue
        
        # 画散点图
        plt.scatter(data['x'], data['y'], 
                    label=styles[stype]['lbl'], 
                    color=styles[stype]['c'], 
                    marker=styles[stype]['m'], 
                    alpha=0.7)
        
        if stype == 'skiplist':
            # 线性拟合: y = a * log(x) + b
            log_x = np.log(data['x'])
            coeffs = np.polyfit(log_x, data['y'], 1)
            model_y = np.polyval(coeffs, log_x)
            
            corr_matrix = np.corrcoef(data['y'], model_y)
            r2 = corr_matrix[0,1]**2
            
            plt.plot(data['x'], model_y, color='blue', linestyle='--', alpha=0.5, 
                     label=f'Log Fit ($R^2={r2:.4f}$)')

    plt.xscale('log')
    
    plt.xlabel('Data Size N (Log Scale)')
    plt.ylabel('Average Search Time (ns)')
    plt.title('Performance Benchmark: SkipList vs AVL vs RBTree')
    plt.grid(True, which="both", linestyle='--', alpha=0.3)
    plt.legend()
    
    output_file = os.path.join(SCRIPT_DIR, 'benchmark_result.png')
    plt.savefig(output_file, dpi=300)
    print(f"搞定！图表已保存到: {output_file}")
    
    try:
        plt.show()
    except:
        pass

if __name__ == "__main__":
    main()