#ifndef STRUCTURES_HPP
#define STRUCTURES_HPP

#include <iostream>
#include <vector>
#include <random>
#include <climits>
#include <algorithm>
#include <set>
#include <string>

// ==========================================
// 抽象基类：定义通用的接口
// 这样在 main 函数里就可以用 DataStructure* 指针来统一操作了
// ==========================================
class DataStructure {
public:
    virtual void insert(int key) = 0;
    virtual bool search(int key) = 0;
    virtual void remove(int key) = 0; // 现在我们要实现这个删除了！
    virtual std::string name() = 0;   // 方便打印日志，知道当前跑的是谁
    virtual ~DataStructure() {}       // 虚析构函数，防止内存泄漏（基操）
};

// ==========================================
// 1. 跳表 (SkipList) - 内存池优化版
// ==========================================
class SkipList : public DataStructure {
private:
    // 经验值：32层足够存几十亿数据了，概率因子 p=0.5 (抛硬币)
    static constexpr int MAX_LEVEL = 32;
    static constexpr double P_FACTOR = 0.5;

    struct Node {
        int key;
        // 这里直接用定长数组！
        // 之前试过用 vector<Node*>，但是 vector 会有额外的间接寻址开销，
        // 换成定长数组虽然每个节点有点浪费空间，但是速度快很多！
        Node* forward[MAX_LEVEL];

        Node(int k) : key(k) {
            // 初始化指针，防止野指针乱指
            for (int i = 0; i < MAX_LEVEL; ++i) forward[i] = nullptr;
        }
    };

    Node* header; // 头节点（哨兵）
    int level;    // 当前跳表的最大层数
    
    // 随机数生成器 (C++11 的新特性，比 rand() 靠谱且均匀)
    std::mt19937 gen;
    std::uniform_real_distribution<> dis;

    // --- 【核心优化点：内存池】 ---
    // 也就是把所有节点都塞到一个大 vector 里。
    // 这样做的好处是：节点在物理内存上是挨在一起的。
    std::vector<Node> nodePool; 

public:
    SkipList(int capacity) : level(0), gen(42), dis(0.0, 1.0) {
        // 极其重要！！预先分配好内存。
        // 如果不 reserve，vector 扩容时会把旧数据搬到新地址，
        // 之前的 Node* 指针全都会失效，程序直接崩溃（Segment Fault）。
        nodePool.reserve(capacity + 2); 
        
        // 创建哨兵头节点，存个最小值
        nodePool.emplace_back(INT_MIN);
        header = &nodePool.back();
    }

    // 抛硬币决定新节点有几层
    int randomLevel() {
        int lvl = 0;
        // 只要随机数 < 0.5 且没超标，就往上盖一层
        while (dis(gen) < P_FACTOR && lvl < MAX_LEVEL - 1) lvl++;
        return lvl;
    }

    void insert(int key) override {
        Node* update[MAX_LEVEL]; // 记录每一层需要更新指针的前驱节点
        Node* current = header;

        // 1. 从最高层往下找，找到每一层要把新节点插在哪
        for (int i = level; i >= 0; i--) {
            while (current->forward[i] && current->forward[i]->key < key)
                current = current->forward[i];
            update[i] = current;
        }

        // 2. 决定新节点的层高
        int newLevel = randomLevel();
        // 如果新层高比当前跳表最高层还高，补齐 header
        if (newLevel > level) {
            for (int i = level + 1; i <= newLevel; i++) update[i] = header;
            level = newLevel;
        }

        // 3. 【内存池分配】直接在 vector 屁股后面构造一个对象
        nodePool.emplace_back(key);
        Node* newNode = &nodePool.back(); // 拿到新节点的地址

        // 4. 修改指针，把新节点串进去
        for (int i = 0; i <= newLevel; i++) {
            newNode->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = newNode;
        }
    }

    bool search(int key) override {
        Node* current = header;
        // 经典的跳表查询逻辑：右移不动了就下移
        for (int i = level; i >= 0; i--) {
            while (current->forward[i] && current->forward[i]->key < key)
                current = current->forward[i];
        }
        current = current->forward[0];
        return (current && current->key == key);
    }

    void remove(int key) override { 
        Node* update[MAX_LEVEL];
        Node* current = header;

        // 1. 先像 Search 一样找到要删除节点的前驱
        for (int i = level; i >= 0; i--) {
            while (current->forward[i] && current->forward[i]->key < key) {
                current = current->forward[i];
            }
            update[i] = current;
        }

        // current 的下一个可能就是目标
        Node* target = current->forward[0];

        // 2. 确认一下找到了没
        if (target && target->key == key) {
            // 3. 逐层断开链接：把前驱指向目标的后继
            for (int i = 0; i <= level; i++) {
                // 如果这一层的前驱并没有指向 target，说明 target 这一层没出现，更高层肯定也没有
                if (update[i]->forward[i] != target) break;
                update[i]->forward[i] = target->forward[i];
            }

            // 4. 如果删掉的是最高层的唯一节点，记得降级
            while (level > 0 && header->forward[level] == nullptr) {
                level--;
            }
        }
    }
    
    std::string name() override { return "SkipList"; }
};

// ==========================================
// 2. AVL 树 (平衡二叉树)
// ==========================================
class AVLTree : public DataStructure {
private:
    struct Node {
        int key;
        Node *left, *right;
        int height; // 维护高度，用于计算平衡因子
        Node(int k) : key(k), left(nullptr), right(nullptr), height(1) {}
    };
    Node* root;

    // 辅助函数：安全获取高度（防止空指针炸了）
    int height(Node* N) { return N ? N->height : 0; }

    // --- 旋转操作 (最绕的部分) ---
    
    // 右旋：处理左边太重的情况 (LL型)
    Node* rightRotate(Node* y) {
        Node* x = y->left; Node* T2 = x->right;
        x->right = y; y->left = T2;
        // 更新高度：记得先更新下面的 y，再更新上面的 x
        y->height = std::max(height(y->left), height(y->right)) + 1;
        x->height = std::max(height(x->left), height(x->right)) + 1;
        return x;
    }

    // 左旋：处理右边太重的情况 (RR型)
    Node* leftRotate(Node* x) {
        Node* y = x->right; Node* T2 = y->left;
        y->left = x; x->right = T2;
        x->height = std::max(height(x->left), height(x->right)) + 1;
        y->height = std::max(height(y->left), height(y->right)) + 1;
        return y;
    }

    // 获取平衡因子
    int getBalance(Node* N) {
        if (!N) return 0;
        return height(N->left) - height(N->right);
    }

    Node* insert(Node* node, int key) {
        // 1. 标准 BST 插入
        if (!node) return new Node(key);
        if (key < node->key) node->left = insert(node->left, key);
        else if (key > node->key) node->right = insert(node->right, key);
        else return node; // 重复值不插

        // 2. 更新高度
        node->height = 1 + std::max(height(node->left), height(node->right));

        // 3. 计算平衡因子
        int balance = getBalance(node);

        // 4. 甚至需要四种旋转... AVL 这里的逻辑开销其实比跳表大
        // LL Case
        if (balance > 1 && key < node->left->key) return rightRotate(node);
        // RR Case
        if (balance < -1 && key > node->right->key) return leftRotate(node);
        // LR Case (先左旋再右旋)
        if (balance > 1 && key > node->left->key) { 
            node->left = leftRotate(node->left); 
            return rightRotate(node); 
        }
        // RL Case (先右旋再左旋)
        if (balance < -1 && key < node->right->key) { 
            node->right = rightRotate(node->right); 
            return leftRotate(node); 
        }
        return node;
    }

    // 找到最小节点（用于删除双子节点的情况）
    Node* minValueNode(Node* node) {
        Node* current = node;
        while (current->left != nullptr)
            current = current->left;
        return current;
    }

    // AVL 删除逻辑（比插入复杂多了！）
    Node* deleteNode(Node* root, int key) {
        if (!root) return root;

        // 1. 标准 BST 删除
        if (key < root->key)
            root->left = deleteNode(root->left, key);
        else if (key > root->key)
            root->right = deleteNode(root->right, key);
        else {
            // 找到了，准备删！
            
            // 情况 A: 只有一个子节点 或者 没子节点
            if ((!root->left) || (!root->right)) {
                Node* temp = root->left ? root->left : root->right;
                
                // 无子节点
                if (!temp) {
                    temp = root;
                    root = nullptr;
                } else { 
                    // 有一个子节点，直接用子节点覆盖当前节点
                    *root = *temp; 
                }
                delete temp; // 释放内存
            } else {
                // 情况 B: 有两个子节点
                // 找右子树里最小的那个（后继节点）来顶替
                Node* temp = minValueNode(root->right);
                root->key = temp->key;
                // 然后去右子树里把那个顶替者删掉
                root->right = deleteNode(root->right, temp->key);
            }
        }

        if (!root) return root; // 如果树空了，直接回

        // 2. 更新高度
        root->height = 1 + std::max(height(root->left), height(root->right));

        // 3. 检查平衡并旋转（跟插入一样）
        int balance = getBalance(root);

        // LL Case
        if (balance > 1 && getBalance(root->left) >= 0)
            return rightRotate(root);
        // LR Case
        if (balance > 1 && getBalance(root->left) < 0) {
            root->left = leftRotate(root->left);
            return rightRotate(root);
        }
        // RR Case
        if (balance < -1 && getBalance(root->right) <= 0)
            return leftRotate(root);
        // RL Case
        if (balance < -1 && getBalance(root->right) > 0) {
            root->right = rightRotate(root->right);
            return leftRotate(root);
        }

        return root;
    }

    // 递归释放内存
    void freeTree(Node* node) {
        if (node) {
            freeTree(node->left);
            freeTree(node->right);
            delete node;
        }
    }

public:
    AVLTree() : root(nullptr) {}
    ~AVLTree() { freeTree(root); } // 析构时清空内存

    void insert(int key) override { root = insert(root, key); }
    
    bool search(int key) override {
        Node* cur = root;
        while(cur) {
            if(key == cur->key) return true;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return false;
    }
    
    void remove(int key) override { 
        root = deleteNode(root, key); 
    }
    std::string name() override { return "AVLTree"; }
};

// ==========================================
// 3. 红黑树 (直接用 STL 的 set)
// ==========================================
class RBTree : public DataStructure {
private:
    std::set<int> tree; // std::set 底层就是红黑树，工业级优化
public:
    void insert(int key) override { tree.insert(key); }
    bool search(int key) override { return tree.find(key) != tree.end(); }
    void remove(int key) override { tree.erase(key); }
    std::string name() override { return "RBTree"; }
};

#endif