#include <functional>
#include <vector>
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <map>

#define nodeSize 7

using namespace std;



struct node {
    int n;
    bool isLeaf;
    int key[nodeSize];
    union {
        node* pointer[nodeSize + 1];
        struct {
            int data[nodeSize];
            node* nextLeaf, * prevLeaf;
        };
    };
    node(int n, bool isLeaf) : n(n), isLeaf(isLeaf) {}
};

void print(node* now);

struct backOp {
    enum { none, ins, del } type;
    int key;
    node* left, * right;
};

struct Btree {
    node* root;
    Btree() { root = new node(0, true); totalNum = 0; height = 1; root->prevLeaf = root->nextLeaf = nullptr; }
    int getHeight() { return height; }
    int getTotal() { return totalNum; }
    bool Get(const int& key, int& res);
    void Put(const int& key, const int& data);
    void Del(const int& key);
    vector<int> Scan(const int& key_left, const int& key_right);
    void Print();
    void ValidCheck();
private:
    int height, totalNum;
    bool _Get(node* now, const int& key, int& res);
    bool _Put(node* now, const int& key, const int& data, backOp* bp);
    bool _Del(node* now, const int& key, backOp* bp);
    void _Scan(node* now, const int& key_left, const int& key_right, vector<int>& ans);
};

//需要特别注意，对于中间节点返回值是0~NodeSize
//对于叶子节点，返回值是-1~NodeSize-1
int binarySearch(int* key, int n, int targetKey, bool isLeaf = false) {
    int l = 0, r = n - 1;
    int ans = n;  // ans初始化为n，即targetKey>=存储的所有key
    while (l <= r) {
        int mid = (l + r) >> 1;
        if (isLeaf) {
            //叶子节点，找到当场返回
            if (key[mid] == targetKey)
                return mid;
            if (key[mid] < targetKey)
                l = mid + 1;
            else
                r = mid - 1;
        }
        else {
            //中间节点，找刚好大于targetKey的第一个key
            if (key[mid] > targetKey) {
                ans = mid;
                r = mid - 1;
            }
            else
                l = mid + 1;
        }
    }
    //叶子节点，没找到对应key返回-1    
    if (isLeaf) return -1;

    return ans;
}

void Btree::Put(const int& key, const int& data) {
    backOp* bp = new backOp;
    bp->type = backOp::none;
    bool fd = _Put(root, key, data, bp);
    if (!fd) ++totalNum;
    if (bp->type == backOp::ins) {
        node* newRoot = new node(1, false);
        newRoot->key[0] = bp->key;
        newRoot->pointer[0] = bp->left;
        newRoot->pointer[1] = bp->right;
        root = newRoot;
        ++height;
    }
}

bool Btree::Get(const int& key, int& res) {
    return _Get(root, key, res);
}

void Btree::Del(const int& key) {
    backOp* bp = new backOp;
    bool fd = _Del(root, key, bp);
    if (fd) --totalNum;
    if (bp->type == backOp::del) {
        if (height > 1) {
            --height;
            root = bp->left;
        }
    }
}

vector<int> Btree::Scan(const int& key_left, const int& key_right) {
    vector<int> ans;
    _Scan(root, key_left, key_right, ans);
    return ans;
}



void Btree::Print() {
    print(root);
}

bool Btree::_Put(node* now, const int& key, const int& data, backOp* bp) {
    if (now->isLeaf) {
        //需要找到第一个大于目标key的 id i，因此当成中间节点传入binarySearch
        int i = binarySearch(now->key, now->n, key);

        if (i > 0 && now->key[i - 1] == key) {
            now->data[i - 1] = data;
            return true;
        }
        //此时，i=第一个大于目标key的 id
        //如果没找到，则i = n
        if (now->n == nodeSize) { //叶子节点满了
            node* newLeaf = new node(nodeSize / 2, true);
            newLeaf->nextLeaf = nullptr;
            int left = nodeSize - newLeaf->n + 1;
            if (i <= left - 1) {
                memcpy(newLeaf->key, now->key + left - 1, sizeof(int) * newLeaf->n);
                memcpy(newLeaf->data, now->data + left - 1, sizeof(int) * newLeaf->n);
                now->n = left;
                for (int j = now->n - 1; j > i; --j)
                    now->key[j] = now->key[j - 1], now->data[j] = now->data[j - 1];
                now->key[i] = key, now->data[i] = data;
            }
            else {
                now->n = left;
                memcpy(newLeaf->key, now->key + left, sizeof(int) * (i - left));
                memcpy(newLeaf->data, now->data + left, sizeof(int) * (i - left));
                memcpy(newLeaf->key + i - left + 1, now->key + i, sizeof(int) * (nodeSize - i));
                memcpy(newLeaf->data + i - left + 1, now->data + i, sizeof(int) * (nodeSize - i));
                newLeaf->key[i - left] = key, newLeaf->data[i - left] = data;
            }
            bp->type = backOp::ins;
            bp->key = newLeaf->key[0];
            bp->left = now;
            bp->right = newLeaf;
            newLeaf->nextLeaf = now->nextLeaf;
            if (now->nextLeaf)
                now->nextLeaf->prevLeaf = newLeaf;
            now->nextLeaf = newLeaf;
            newLeaf->prevLeaf = now;
        }
        else {
            ++now->n;
            for (int j = now->n - 1; j > i; --j)
                now->key[j] = now->key[j - 1], now->data[j] = now->data[j - 1];
            now->key[i] = key, now->data[i] = data;
        }
        return false;
    }

    int num = binarySearch(now->key, now->n, key);
    bool fd = _Put(now->pointer[num], key, data, bp);

    if (bp->type == backOp::ins) {
        if (now->n == nodeSize) {
            node* newNode = new node(nodeSize / 2, false);
            int left = nodeSize - newNode->n;

            if (left == num) {
                newNode->pointer[newNode->n] = now->pointer[now->n];
                for (int i = newNode->n - 1; i >= 0; --i)
                    newNode->key[i] = now->key[i + left], newNode->pointer[i] = now->pointer[i + left];
                newNode->pointer[0] = bp->right;
                now->pointer[left] = bp->left;
                now->n = left;
                // bp->key不变
            }
            else if (left > num) {
                //left   up
                //0... num,...left left+1 .....nodeSize-1
                newNode->pointer[newNode->n] = now->pointer[now->n];
                for (int i = newNode->n - 1; i >= 0; --i)
                    newNode->key[i] = now->key[i + left], newNode->pointer[i] = now->pointer[i + left];

                int bp_key = now->key[left - 1];
                now->pointer[left] = now->pointer[left - 1];
                for (int i = left - 1; i > num; --i)
                    now->key[i] = now->key[i - 1], now->pointer[i] = now->pointer[i - 1];
                now->key[num] = bp->key;
                now->pointer[num] = bp->left;
                now->pointer[num + 1] = bp->right;

                bp->key = bp_key;
                now->n = left;
            }
            else {
                int bp_key = now->key[left];
                newNode->pointer[newNode->n] = now->pointer[now->n];
                for (int i = left + 1; i < num; ++i)
                    newNode->key[i - left - 1] = now->key[i], newNode->pointer[i - left - 1] = now->pointer[i];
                for (int i = num; i < now->n; ++i)
                    newNode->key[i - left] = now->key[i], newNode->pointer[i - left] = now->pointer[i];

                newNode->key[num - left - 1] = bp->key, newNode->pointer[num - left - 1] = bp->left;
                newNode->pointer[num - left] = bp->right;
                bp->key = bp_key;
                now->n = left;
            }

            bp->left = now;
            bp->right = newNode;
        }
        else {
            if (now->n == num) {
                now->key[num] = bp->key;
                now->pointer[num] = bp->left;
                now->pointer[num + 1] = bp->right;
            }
            else {
                now->pointer[now->n + 1] = now->pointer[now->n];
                for (int j = now->n; j > num; --j)
                    now->key[j] = now->key[j - 1], now->pointer[j] = now->pointer[j - 1];
                now->pointer[num + 1] = bp->right;
                now->key[num] = bp->key, now->pointer[num] = bp->left;
            }
            ++now->n;
            bp->type = backOp::none;
        }
    }
    return fd;
}

bool Btree::_Get(node* now, const int& key, int& res) {
    if (now->isLeaf) {
        int num = binarySearch(now->key, now->n, key, true);
        if (num == -1) return false;
        res = now->data[num];
        return true;
    }

    int num = binarySearch(now->key, now->n, key);
    return _Get(now->pointer[num], key, res);
}

bool Btree::_Del(node* now, const int& key, backOp* bp) {
    if (now->isLeaf) {
        auto i = binarySearch(now->key, now->n, key, true);

        //目标key存在
        if (i >= 0) {
            if (now->n == 1) {
                if (now->prevLeaf)
                    now->prevLeaf->nextLeaf = now->nextLeaf;
                if (now->nextLeaf)
                    now->nextLeaf->prevLeaf = now->prevLeaf;
                delete now;
                bp->type = backOp::del;
                bp->left = nullptr;
            }
            else {
                for (int j = i; j < now->n - 1; ++j)
                    now->key[j] = now->key[j + 1], now->data[j] = now->data[j + 1];
                --now->n;
            }
            return true;
        }
        return false;
    }

    int num = binarySearch(now->key, now->n, key);
    bool fd = _Del(now->pointer[num], key, bp);

    if (bp->type == backOp::del) {
        if (bp->left != nullptr) {
            bp->type = backOp::none;
            now->pointer[num] = bp->left;
            return fd;
        }
        if (now->n == 1) {
            bp->left = now->pointer[1 - num];
            delete now;
        }
        else {
            for (int i = num; i < now->n - 1; ++i)
                now->key[i] = now->key[i + 1], now->pointer[i] = now->pointer[i + 1];
            if (num < now->n)
                now->pointer[now->n - 1] = now->pointer[now->n];
            --now->n;
            bp->type = backOp::none;
        }
    }
    return fd;
}



void Btree::_Scan(node* now, const int& key_left, const int& key_right, vector<int>& ans)
{
    if (now->isLeaf) {
        auto i = binarySearch(now->key, now->n, key_left);
        if (i > 0 && now->key[i - 1] == key_left)
            --i;
        if (i == now->n) {
            now = now->nextLeaf;
            i = 0;
        }
        while (now != nullptr && now->key[i] <= key_right) {
            ans.push_back(now->data[i]);
            ++i;
            if (i == now->n) now = now->nextLeaf, i = 0;
        }
        return;
    }
    int num = binarySearch(now->key, now->n, key_left);
    return _Scan(now->pointer[num], key_left, key_right, ans);
}

void print(node* now) {
    if (now->isLeaf) {
        printf("kv = ");
        for (int i = 0; i < now->n; ++i)
            printf("%d-%d, ", now->key[i], now->data[i]);
        printf("\n");
        return;
    }

    printf("key = ");
    for (int i = 0; i < now->n; ++i)
        printf("%d, ", now->key[i]);
    printf("\n");
    for (int i = 0; i <= now->n; ++i)
        print(now->pointer[i]);
}



Btree bt;
map<int, int> mp;

void testPut();
void testDel();
void testScan();

int main() {
    testPut();
    // testDel();   
    // testScan();
    // testDel(); 
    // testScan();
    return 0;
}

void testScan() {
    cout << "scan start" << endl;
    int x = rand(), y = min(((long long)rand() + x), (long long)INT32_MAX);
    vector<int> ans = bt.Scan(x, y);
    int j = 0;
    for (auto i = mp.lower_bound(x); i != mp.upper_bound(y); ++i) {
        if (i->second != ans[j]) {
            cout << "wrong scan" << endl;
            return;
        }
        ++j;
    }
    if (mp.size() != bt.getTotal()) {
        cout << "size error" << endl;
        return;
    }
    cout << "pass scan" << endl;
}

void testDel()
{
    cout << "del start" << endl;
    vector<int> vect;
    int times;

    cin >> times;
    for (int i = 0; i < times; ++i)
    {
        int x = rand() % 505550;
        int y = rand() % 50050;
        vect.push_back(x);
        bt.Put(x, y);
        mp[x] = y;
        // printf("%d ", x);
    }


    // cout << endl;
    double delta;
    cin >> delta;
    for (auto& i : vect)
    {
        if (rand() * 1.0 / RAND_MAX < delta)
        {
            mp.erase(i), bt.Del(i);
            // printf("-%d ", i);
        }
    }
    // printf("\n");
    for (auto& i : vect)
    {
        int y;
        if (mp.count(i) != bt.Get(i, y))
        {
            cout << "del wrong" << endl;
            return;
        }
    }
    if (mp.size() != bt.getTotal())
    {
        cout << "size error" << endl;
        return;
    }
    cout << "pass del" << endl;
}

void testPut()
{
    cout << "put start" << endl;
    int times = 20000000;
    for (int i = 0; i < times; ++i)
    {
        if(i % 10000 == 0) std::cout << i << std::endl;
        int x = rand() % 505550;
        int y = rand() % 50050;
        bt.Put(x, y);
        mp[x] = y;
    }
    bt.Print();
    // bt.ValidCheck();
    for (auto& i : mp)
    {
        int y = i.second;
        int fdy;
        bool fd = bt.Get(i.first, fdy);
        if (!fd || fdy != y)
        {
            cout << "found wrong!" << endl;
            if (!fd)
                printf("x = %d, y = %d, your y not found\n", i.first, i.second);
            else
                printf("x = %d, y = %d, your y = %d\n", i.first, i.second, fdy);
        }
    }
    // cin >> times;
    for (int i = 0; i < times; ++i)
    {
        int x = rand(), y;
        if (mp.count(x) == 0 && bt.Get(x, y))
        {
            cout << "found wrong2!" << endl;
        }
    }
    if (mp.size() != bt.getTotal())
    {
        cout << "size error" << endl;
        return;
    }
    cout << "pass put!" << endl;
}

void
Btree::ValidCheck() {
    function<void(node*, int, int)> check = [&](node* now, int l, int r)->void {
        if (now->isLeaf) {
            for (int i = 0; i < now->n; ++i) {
                if (!(now->key[i] < r && now->key[i] >= l) || (i > 0 && now->key[i] <= now->key[i - 1])) {
                    printf("leaf node not correct!\n");
                    return;
                }
            }
            return;
        }
        for (int i = 0; i < now->n; ++i) {
            if (!(now->key[i] < r && now->key[i] >= l) || (i > 0 && now->key[i] <= now->key[i - 1])) {
                printf("internal node not correct!\n");
                return;
            }
        }
        for (int i = 0; i <= now->n; ++i)
            check(now->pointer[i], i == 0 ? l : now->key[i - 1], i == now->n ? r : min(r, now->key[i]));
    };
    check(root, -1, INT32_MAX);
}
