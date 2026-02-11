#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSMN_PARENT_LINKS
#include "jsmn.h"

#define MAX_KEYS 1024
#define MAX_PATH 512

// ANSI Color Codes
#define COLOR_RESET  "\x1b[0m"
#define COLOR_BOLD   "\x1b[1m"
#define COLOR_DIM    "\x1b[2m"
#define COLOR_CYAN   "\x1b[36m"
#define COLOR_GREEN  "\x1b[32m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_BLUE   "\x1b[34m"
#define COLOR_MAGENTA "\x1b[35m"
#define COLOR_RED    "\x1b[31m"
#define COLOR_WHITE  "\x1b[37m"

typedef struct {
    int token_index;
    char path[MAX_PATH];
} JsonNode;

static int get_token_path_recursive(const char *json, jsmntok_t *tokens, int index, char *path, size_t size);

void get_token_path(const char *json, jsmntok_t *tokens, int index, char *path, size_t size) {
    if (size == 0) return;
    int written = get_token_path_recursive(json, tokens, index, path, size);
    if (written < 0 || (size_t)written >= size) {
        if (size > 3) {
            path[size - 4] = '.';
            path[size - 3] = '.';
            path[size - 2] = '.';
            path[size - 1] = '\0';
        }
    }
}

static int get_token_path_recursive(const char *json, jsmntok_t *tokens, int index, char *path, size_t size) {
    if (index == -1) {
        return snprintf(path, size, "root");
    }

    int parent = tokens[index].parent;
    int parent_is_key = (parent != -1 && tokens[parent].type == JSMN_STRING);
    int parent_is_array = (parent != -1 && tokens[parent].type == JSMN_ARRAY);

    int next_index_to_recurse = -1;
    if (parent_is_key) {
        next_index_to_recurse = tokens[parent].parent;
    } else if (parent_is_array) {
        next_index_to_recurse = parent;
    }

    int written = get_token_path_recursive(json, tokens, next_index_to_recurse, path, size);
    if (written < 0 || (size_t)written >= size) return written;

    if (parent_is_key) {
        int key_len = tokens[parent].end - tokens[parent].start;
        return written + snprintf(path + written, size - written, ".%.*s", key_len, json + tokens[parent].start);
    } else if (parent_is_array) {
        int arr_idx = 0;
        for (int i = 0; i < index; i++) {
            if (tokens[i].parent == parent) arr_idx++;
        }
        return written + snprintf(path + written, size - written, "[%d]", arr_idx);
    }
    return written;
}

void print_header(const char *filename) {
    printf("\n%s%s==========================%s\n", COLOR_BOLD, COLOR_CYAN, COLOR_RESET);
    printf("%s%s      List Keys v1.0        %s\n", COLOR_BOLD, COLOR_WHITE, COLOR_RESET);
    if (filename) {
        printf("%s%s  File: %s%s\n", COLOR_BOLD, COLOR_DIM, filename, COLOR_RESET);
    }
    printf("%s%s==========================%s\n", COLOR_BOLD, COLOR_CYAN, COLOR_RESET);
}

void print_keys_simple(const char *json, jsmntok_t *tokens, int count, int object_index) {
    int found_key = 0;
    for (int j = 0; j < count; j++) {
        if (tokens[j].parent == object_index && tokens[j].type == JSMN_STRING) {
            if (found_key) printf(" ");
            printf("%.*s", tokens[j].end - tokens[j].start, json + tokens[j].start);
            found_key = 1;
        }
    }
    printf("\n");
}

void print_keys_fancy(const char *json, jsmntok_t *tokens, int count, int object_index) {
    int found_key = 0;
    printf("  %s↳ %s", COLOR_DIM, COLOR_RESET);
    for (int j = 0; j < count; j++) {
        if (tokens[j].parent == object_index && tokens[j].type == JSMN_STRING) {
            if (found_key) printf("%s, %s", COLOR_DIM, COLOR_RESET);

            const char *key_color = COLOR_GREEN; // Default: Primitives
            if (j + 1 < count) {
                jsmntok_t *val = &tokens[j+1];
                if (val->type == JSMN_ARRAY) {
                    // Check if first element is an object
                    if (val->size > 0 && j + 2 < count && tokens[j+2].type == JSMN_OBJECT) {
                        key_color = COLOR_MAGENTA; // Array of objects
                    } else {
                        key_color = COLOR_YELLOW;  // Simple array
                    }
                } else if (val->type == JSMN_OBJECT) {
                    key_color = COLOR_BLUE;    // Object (e.g. "nest")
                }
            }

            printf("%s%s%.*s%s", COLOR_BOLD, key_color, tokens[j].end - tokens[j].start, json + tokens[j].start, COLOR_RESET);
            found_key = 1;
        }
    }
    if (!found_key) printf("%s(No keys found)%s", COLOR_DIM, COLOR_RESET);
    printf("\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <json_file> [path]\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Unable to open file %s\n", argv[1]);
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *json_string = malloc(file_size + 1);
    if (!json_string) {
        fclose(fp);
        return 1;
    }
    fread(json_string, 1, file_size, fp);
    fclose(fp);
    json_string[file_size] = '\0';

    jsmn_parser p;
    jsmntok_t t[MAX_KEYS];
    jsmn_init(&p);
    int r = jsmn_parse(&p, json_string, file_size, t, MAX_KEYS);

    if (r < 0) {
        fprintf(stderr, "Failed to parse JSON: %d\n", r);
        free(json_string);
        return 1;
    }

    JsonNode nodes[100];
    int node_count = 0;
    for (int i = 0; i < r; i++) {
        if (t[i].type == JSMN_OBJECT) {
            nodes[node_count].token_index = i;
            get_token_path(json_string, t, i, nodes[node_count].path, MAX_PATH);
            node_count++;
            if (node_count >= 100) break;
        }
    }

    // Non-interactive mode
    if (argc == 3) {
        for (int i = 0; i < node_count; i++) {
            if (strcmp(nodes[i].path, argv[2]) == 0) {
                print_keys_simple(json_string, t, r, nodes[i].token_index);
                free(json_string);
                return 0;
            }
        }
        free(json_string);
        return 1;
    }

    // Interactive mode
    print_header(argv[1]);
    while (1) {
        printf("\n%s%sAvailable Nodes:%s\n", COLOR_BOLD, COLOR_YELLOW, COLOR_RESET);
        for (int i = 0; i < node_count; i++) {
            printf("  %s%2d)%s %s%s%s\n", COLOR_CYAN, i + 1, COLOR_RESET, COLOR_BOLD, nodes[i].path, COLOR_RESET);
        }
        printf("   %s0)%s %sExit%s\n", COLOR_RED, COLOR_RESET, COLOR_DIM, COLOR_RESET);

        int choice;
        printf("\n%sSelect a node%s > ", COLOR_BOLD, COLOR_RESET);
        if (scanf("%d", &choice) != 1 || choice == 0) break;

        if (choice > 0 && choice <= node_count) {
            printf("\n%sKeys in %s%s:%s\n", COLOR_BOLD, COLOR_BLUE, nodes[choice - 1].path, COLOR_RESET);
            print_keys_fancy(json_string, t, r, nodes[choice - 1].token_index);
            printf("%s---------------------------------------%s\n", COLOR_DIM, COLOR_RESET);
        }
    }

    printf("\n%sGoodbye!%s\n", COLOR_GREEN, COLOR_RESET);
    free(json_string);
    return 0;
}
