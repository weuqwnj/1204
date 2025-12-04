#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define MAX_STUDENTS 100000

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
} Student;

typedef struct {
    long long comparisons;
} OpMetrics;

typedef struct {
    Student arr[MAX_STUDENTS];
    int n;
} UnsortedArray;

typedef struct {
    Student arr[MAX_STUDENTS];
    int n;
} SortedArray;

typedef struct AVLNode {
    Student val;
    struct AVLNode *l, *r;
    int h;
} AVLNode;

typedef struct {
    AVLNode* root;
} AVLTree;

Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) return NULL;
    char line[MAX_LINE_LEN];
    int capacity = 64, count = 0;
    Student* arr = (Student*)malloc(sizeof(Student)*capacity);
    if (!arr) { fclose(fp); return NULL; }
    if (!fgets(line, sizeof(line), fp)) { fclose(fp); free(arr); *out_count=0; return NULL; }
    while (fgets(line, sizeof(line), fp)) {
        if (count >= capacity) {
            capacity *= 2;
            Student* tmp = (Student*)realloc(arr, sizeof(Student)*capacity);
            if (!tmp) { free(arr); fclose(fp); return NULL; }
            arr = tmp;
        }
        Student s;
        char* token = strtok(line, ",");
        if (!token) continue; s.id = atoi(token);
        token = strtok(NULL, ",");
        if (!token) continue; strncpy(s.name, token, MAX_NAME_LEN); s.name[MAX_NAME_LEN-1] = '\0';
        token = strtok(NULL, ",");
        if (!token) continue; s.gender = token[0];
        token = strtok(NULL, ",");
        if (!token) continue; s.korean = atoi(token);
        token = strtok(NULL, ",");
        if (!token) continue; s.english = atoi(token);
        token = strtok(NULL, ",");
        if (!token) continue; s.math = atoi(token);
        size_t L = strlen(s.name);
        while (L>0 && (s.name[L-1]=='\r' || s.name[L-1]=='\n')) s.name[--L] = '\0';
        arr[count++] = s;
    }
    fclose(fp);
    Student* tight = (Student*)realloc(arr, sizeof(Student)*count);
    if (!tight) { *out_count=count; return arr; }
    *out_count = count;
    return tight;
}

int cmp_id_key_student(int key_id, const Student* s, OpMetrics* met) {
    met->comparisons++;
    if (key_id < s->id) return -1;
    if (key_id > s->id) return 1;
    return 0;
}

void ua_init(UnsortedArray* ua) { ua->n = 0; }

void ua_insert(UnsortedArray* ua, const Student* s) {
    if (ua->n >= MAX_STUDENTS) return;
    ua->arr[ua->n++] = *s;
}

int ua_search(const UnsortedArray* ua, int target_id, OpMetrics* met) {
    for (int i = 0; i < ua->n; ++i) {
        int c = cmp_id_key_student(target_id, &ua->arr[i], met);
        if (c == 0) return i;
    }
    return -1;
}

bool ua_delete(UnsortedArray* ua, int target_id, OpMetrics* met) {
    int idx = ua_search(ua, target_id, met);
    if (idx < 0) return false;
    for (int i = idx + 1; i < ua->n; ++i) {
        ua->arr[i-1] = ua->arr[i];
    }
    ua->n--;
    return true;
}

void sa_init(SortedArray* sa) { sa->n = 0; }

int sa_binary_search(const SortedArray* sa, int target_id, OpMetrics* met) {
    int lo = 0, hi = sa->n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int c = cmp_id_key_student(target_id, &sa->arr[mid], met);
        if (c == 0) return mid;
        else if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return -1;
}

int sa_lower_bound(const SortedArray* sa, int target_id, OpMetrics* met) {
    int lo = 0, hi = sa->n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        int c = cmp_id_key_student(target_id, &sa->arr[mid], met);
        if (c <= 0) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

void sa_insert(SortedArray* sa, const Student* s, OpMetrics* met) {
    if (sa->n >= MAX_STUDENTS) return;
    int pos = sa_lower_bound(sa, s->id, met);
    for (int i = sa->n; i > pos; --i) {
        sa->arr[i] = sa->arr[i-1];
    }
    sa->arr[pos] = *s;
    sa->n++;
}

bool sa_delete(SortedArray* sa, int target_id, OpMetrics* met) {
    int idx = sa_binary_search(sa, target_id, met);
    if (idx < 0) return false;
    for (int i = idx + 1; i < sa->n; ++i) {
        sa->arr[i-1] = sa->arr[i];
    }
    sa->n--;
    return true;
}

void avl_tree_init(AVLTree* t) { t->root = NULL; }

int avl_h2(AVLNode* n){ return n ? n->h : 0; }
int avl_max2(int a,int b){ return a>b?a:b; }

AVLNode* avl_new2(const Student* v){
    AVLNode* n = (AVLNode*)malloc(sizeof(AVLNode));
    n->val = *v; n->l = n->r = NULL; n->h = 1; return n;
}

AVLNode* avl_rot_r2(AVLNode* y){
    AVLNode* x = y->l; AVLNode* T2 = x->r;
    x->r = y; y->l = T2;
    y->h = avl_max2(avl_h2(y->l), avl_h2(y->r))+1;
    x->h = avl_max2(avl_h2(x->l), avl_h2(x->r))+1;
    return x;
}

AVLNode* avl_rot_l2(AVLNode* x){
    AVLNode* y = x->r; AVLNode* T2 = y->l;
    y->l = x; x->r = T2;
    x->h = avl_max2(avl_h2(x->l), avl_h2(x->r))+1;
    y->h = avl_max2(avl_h2(y->l), avl_h2(y->r))+1;
    return y;
}

AVLNode* avl_insert_rec2(AVLNode* node, const Student* v, OpMetrics* met){
    if (!node) return avl_new2(v);
    int c = cmp_id_key_student(v->id, &node->val, met);
    if (c < 0) node->l = avl_insert_rec2(node->l, v, met);
    else if (c > 0) node->r = avl_insert_rec2(node->r, v, met);
    else node->r = avl_insert_rec2(node->r, v, met);
    node->h = 1 + avl_max2(avl_h2(node->l), avl_h2(node->r));
    int balance = avl_h2(node->l) - avl_h2(node->r);
    if (balance > 1 && cmp_id_key_student(v->id, &node->l->val, met) < 0)
        return avl_rot_r2(node);
    if (balance < -1 && cmp_id_key_student(v->id, &node->r->val, met) > 0)
        return avl_rot_l2(node);
    if (balance > 1 && cmp_id_key_student(v->id, &node->l->val, met) > 0) {
        node->l = avl_rot_l2(node->l);
        return avl_rot_r2(node);
    }
    if (balance < -1 && cmp_id_key_student(v->id, &node->r->val, met) < 0) {
        node->r = avl_rot_r2(node->r);
        return avl_rot_l2(node);
    }
    return node;
}

void avl_insert2(AVLTree* t, const Student* v, OpMetrics* met) {
    t->root = avl_insert_rec2(t->root, v, met);
}

Student* avl_search2(AVLTree* t, int target_id, OpMetrics* met) {
    AVLNode* cur = t->root;
    while (cur) {
        int c = cmp_id_key_student(target_id, &cur->val, met);
        if (c == 0) return &cur->val;
        else if (c < 0) cur = cur->l;
        else cur = cur->r;
    }
    return NULL;
}

AVLNode* avl_min_node(AVLNode* node){
    AVLNode* cur = node;
    while (cur && cur->l) cur = cur->l;
    return cur;
}

AVLNode* avl_delete_rec2(AVLNode* root, int target_id, OpMetrics* met){
    if (!root) return NULL;
    int c = cmp_id_key_student(target_id, &root->val, met);
    if (c < 0) {
        root->l = avl_delete_rec2(root->l, target_id, met);
    } else if (c > 0) {
        root->r = avl_delete_rec2(root->r, target_id, met);
    } else {
        if (!root->l || !root->r) {
            AVLNode* tmp = root->l ? root->l : root->r;
            if (!tmp) {
                free(root);
                return NULL;
            } else {
                *root = *tmp;
                free(tmp);
            }
        } else {
            AVLNode* tmp = avl_min_node(root->r);
            root->val = tmp->val;
            root->r = avl_delete_rec2(root->r, tmp->val.id, met);
        }
    }
    root->h = 1 + avl_max2(avl_h2(root->l), avl_h2(root->r));
    int balance = avl_h2(root->l) - avl_h2(root->r);
    if (balance > 1 && avl_h2(root->l->l) >= avl_h2(root->l->r))
        return avl_rot_r2(root);
    if (balance > 1 && avl_h2(root->l->l) < avl_h2(root->l->r)) {
        root->l = avl_rot_l2(root->l);
        return avl_rot_r2(root);
    }
    if (balance < -1 && avl_h2(root->r->r) >= avl_h2(root->r->l))
        return avl_rot_l2(root);
    if (balance < -1 && avl_h2(root->r->r) < avl_h2(root->r->l)) {
        root->r = avl_rot_r2(root->r);
        return avl_rot_l2(root);
    }
    return root;
}

bool avl_delete2(AVLTree* t, int target_id, OpMetrics* met) {
    if (!t->root) return false;
    t->root = avl_delete_rec2(t->root, target_id, met);
    return true;
}

void avl_free2(AVLNode* n){
    if (!n) return;
    avl_free2(n->l);
    avl_free2(n->r);
    free(n);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s students.csv\n", argv[0]);
        return 1;
    }
    int n = 0;
    Student* arr = load_students(argv[1], &n);
    if (!arr) {
        fprintf(stderr, "load failed\n");
        return 1;
    }

    UnsortedArray ua; ua_init(&ua);
    SortedArray   sa; sa_init(&sa);
    AVLTree       at; avl_tree_init(&at);

    OpMetrics met_ins_ua = {0}, met_ins_sa = {0}, met_ins_avl = {0};

    for (int i = 0; i < n && i < MAX_STUDENTS; ++i) {
        ua_insert(&ua, &arr[i]);
        sa_insert(&sa, &arr[i], &met_ins_sa);
        avl_insert2(&at, &arr[i], &met_ins_avl);
    }

    printf("Insertion comparisons:\n");
    printf("Unsorted Array: %lld\n", met_ins_ua.comparisons);
    printf("Sorted Array  : %lld\n", met_ins_sa.comparisons);
    printf("AVL Tree      : %lld\n", met_ins_avl.comparisons);

    int tests = (n < 10 ? n : 10);
    OpMetrics met_find_ua = {0}, met_find_sa = {0}, met_find_avl = {0};

    for (int i = 0; i < tests; ++i) {
        int key = arr[i].id;
        ua_search(&ua, key, &met_find_ua);
        sa_binary_search(&sa, key, &met_find_sa);
        avl_search2(&at, key, &met_find_avl);
    }

    printf("Search comparisons (for %d keys):\n", tests);
    printf("Unsorted Array: %lld\n", met_find_ua.comparisons);
    printf("Sorted Array  : %lld\n", met_find_sa.comparisons);
    printf("AVL Tree      : %lld\n", met_find_avl.comparisons);

    OpMetrics met_del_ua = {0}, met_del_sa = {0}, met_del_avl = {0};

    for (int i = 0; i < tests; ++i) {
        int key = arr[i].id;
        ua_delete(&ua, key, &met_del_ua);
        sa_delete(&sa, key, &met_del_sa);
        avl_delete2(&at, key, &met_del_avl);
    }

    printf("Delete comparisons (for %d keys):\n", tests);
    printf("Unsorted Array: %lld\n", met_del_ua.comparisons);
    printf("Sorted Array  : %lld\n", met_del_sa.comparisons);
    printf("AVL Tree      : %lld\n", met_del_avl.comparisons);

    avl_free2(at.root);
    free(arr);
    return 0;
}