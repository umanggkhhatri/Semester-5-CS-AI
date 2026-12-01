#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define N 100000

typedef struct Node {
    int data;
    struct Node *left, *right;
} Node;

Node *new_node(int data) {
    Node *n = malloc(sizeof(Node));
    if (n == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    n->data = data;
    n->left = NULL;
    n->right = NULL;
    return n;
}

Node *insert(Node *root, int data) {
    if (root == NULL) return new_node(data);
    if (data < root->data) root->left = insert(root->left, data);
    else root->right = insert(root->right, data);
    return root;
}

void preorder(Node *root, long *count) {
    if (root == NULL) return;
    (*count)++;
    preorder(root->left, count);
    preorder(root->right, count);
}

void postorder(Node *root, long *count) {
    if (root == NULL) return;
    postorder(root->left, count);
    postorder(root->right, count);
    (*count)++;
}

void free_tree(Node *root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

int main(void) {
    Node *root = NULL;

    srand(12345); //fixed seed 
    for (int i = 0; i < N; i++) {
        int val = rand();
        root = insert(root, val);
    }

    long preorder_count = 0;
    preorder(root, &preorder_count);

    printf("Worker 3: PID = %d, PPID = %d\n", getpid(), getppid());
    printf("Worker 3: Preorder traversal completed.\n");

    long postorder_count = 0;
    postorder(root, &postorder_count);

    printf("Worker 3: Postorder traversal completed.\n");
    printf("Worker 3: Preorder nodes = %ld\n", preorder_count);
    printf("Worker 3: Postorder nodes = %ld\n", postorder_count);
    fflush(stdout);

    free_tree(root);

    return EXIT_SUCCESS;
}