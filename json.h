#ifndef JSON_H
#define JSON_H

#include <stdbool.h>

/*
 * Public API
 ====================================================================== */ 

typedef struct Object Object;
typedef struct List List;
typedef struct HashMap HashMap;
typedef struct String String;

typedef struct {
  bool spaces_for_tabs;
  int tab_size;
} Format;

typedef enum {
  OBJECT_MAP,
  OBJECT_STRING,
  OBJECT_NUMBER,
  OBJECT_BOOLEAN,
  OBJECT_NULL,
  OBJECT_LIST,
} ObjectType;


/* ============================ Json ================================== */ 

/* Json file to Object tree. */
  Object *parse_json_file(const char *file_path);

/* Check Object type. */
  bool is_number(Object *obj);
  bool is_string(Object *obj);
  bool is_list(Object *obj);
  bool is_map(Object *obj);
  bool is_null(Object *obj);
  bool is_boolean(Object *obj);

/*
 * Cast Object to type. 
 * Crashes if type doesn't match.
 *
 * */
  char*    as_string(Object *obj);
  double   as_number(Object *obj);
  bool     as_boolean(Object *obj);
  List*    as_list(Object *obj);
  HashMap* as_map(Object *obj);

/*
 * Object tree to json null terminated char array
 * 'format' argument, NULL uses default values.
 * 'length' argument, pointer to store the length of the output. 
 */
  char *object_to_string(Object *obj, Format *format, size_t *length);

/* Print an Object to stdout */
  void print_object(Object *obj, Format *format);

/*
 * Write directly to a file.
 * Returns true on success. 
 */
  bool write_json_object_file(Object *obj, const char *file_path, Format *format);

/* Create new Object. */
  Object *new_object(ObjectType type);

/* Check if a key exists in an Object, crashes if obj is not a Map.*/
  bool object_has_key(Object *obj, const char *key);

/* Get a value from an Object. crashes if obj is not a Map. */
  Object *object_get(Object *obj, const char *key);
  
/* Put a value into an Object, crashes if obj is not a Map. */
  void object_put(Object *obj, const char *key, Object *value);

/* Delete a record from an Object, crashes if obj is not a Map. */
  void object_delete(Object *obj, const char *key);

/* Convert char array into json String Object. */
  Object *string_object(const char *str);

/* Convert double into json number Object. */
  Object *number_object(double number);

/* Convert C bool into json boolean Object. */
  Object *boolean_object(bool boolean);

/* Convert Object list into json Array Object. */
  Object *list_object(List *list);

/* Convert HashMap into json Object. */
  Object *map_object(HashMap *map);


/* =========================== HashMap ================================ */ 

/* Create new HashMap, initialized to 0. */
  HashMap *new_hashmap(size_t cap);

/* Check if a key exists in a HashMap. */
  bool map_has_key(HashMap *map, const char *key);

/* Get a value from a HashMap. */
  Object *map_get(HashMap *map, const char *key);

/* Put a value into a HashMap. */
  void map_put(HashMap *map, const char *key, Object *value);

/* Delete a record from a HashMap. */
  void map_delete(HashMap *map, const char *key);

/* Free a HashMap. */
  void free_map(HashMap **map);

/* ==================================================================== */


/* ============================= List ================================= */ 

/*
 * Create new List of Objects.
 * Objects hold the information about the type.
 * 
 * */
  List *new_list(size_t cap);

/* Append an item to a List. */
  void list_append(List *list, Object *item);

/* Add an item to a List in an index, crashes if index leaves a gap */
  void list_add(List *list, Object *obj, size_t index);

/* Get an item from a List, crashes if index is out of bound. */
  Object list_get(List *list, size_t index);

/* Remove an item from a List, ignores out of bound indices. */
  void list_remove(List *list, size_t index);

/* Free a List. */
  void free_list(List **list);

/* ==================================================================== */


/* ============================ String ================================ */ 

/* Create a new String. */
  String *new_string(size_t cap);

/* Create a String using a const char array. */
  String *to_string(const char *src);

/* Get null terminated char array from a String. */
  char *to_chars(String *str);

/* Create a String using a char array. */
  String *to_nstring(char *src, size_t len);

/* Append a char to a String. */
  void string_append(String *str, char c);

/* Append text to a String. */
  void string_nappend(String *str, char *src, size_t len);

/* Concatenate two Strings. */
  String *string_concat(String *str1, String *str2);

/* Check if two strings has the same value. */
  bool strings_equal(String *str1, String *str2);

/* Free a String. */
  void free_string(String **str);

/* ==================================================================== */

/* ==================================================================== */


#ifdef JSON_IMPLEMENTATION

/*
 * Implementation
 ====================================================================== */ 

struct List {
  Object *data;
  size_t cap;
  size_t count;
};

struct String {
  char *data;
  size_t cap;
  size_t count;
};

typedef struct {
  String *key;
  Object *value;
  bool is_occupied;
} KeyValue;

struct HashMap {
  KeyValue *data;
  size_t cap;
  size_t count;
};

struct Object {
  ObjectType type;
  union {
    HashMap *map;
    List *list;
    String *string;
    double number;
    bool boolean;
  };
};

bool is_number(Object *obj) { return obj->type == OBJECT_NUMBER;  }
bool is_string(Object *obj) { return obj->type == OBJECT_STRING;  }
bool is_list(Object *obj)   { return obj->type == OBJECT_LIST;    }
bool is_map(Object *obj)    { return obj->type == OBJECT_MAP;     }
bool is_null(Object *obj)   { return obj->type == OBJECT_NULL;    }
bool is_boolean(Object *obj){ return obj->type == OBJECT_BOOLEAN; }

#define grow_da(arr, factor)                                               \
  do {                                                                     \
    (arr)->cap *= (factor);                                                \
    (arr)->data = realloc((arr)->data, (arr)->cap * sizeof(*(arr)->data)); \
  }while(0)

#define da_append(arr, i)                             \
  do {                                                \
    if((arr)->count >= (arr)->cap) grow_da((arr), 2); \
    (arr)->data[(arr)->count++] = (i);                \
  }while(0)

#define string_add_text(str, src, length)                            \
  do {                                                               \
    if((str)->count + (length) > (str)->cap) {                       \
      (str)->cap += (length);                                        \
      (str)->cap *= 2;                                               \
      (str)->data = realloc((str)->data, (str)->cap * sizeof(char)); \
    }                                                                \
    memcpy(&(str)->data[(str)->count], src, (length));               \
    (str)->count += length;                                          \
  }while(0)

#include <stdlib.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <inttypes.h>

char *as_string(Object *obj){
  if(obj->type != OBJECT_STRING) {
    printf("Not a string\n");
    exit(1);
  }
  char *chars = obj->string->data;
  chars[obj->string->count] = 0;
  return chars;
}

double as_number(Object *obj){
  if(obj->type != OBJECT_NUMBER) {
    printf("Not a number\n");
    exit(1);
  }
  return obj->number;
}

bool as_boolean(Object *obj){
  if(obj->type != OBJECT_BOOLEAN) {
    printf("Not a boolean\n");
    exit(1);
  }
  return obj->boolean;
}

List *as_list(Object *obj){
  if(obj->type != OBJECT_LIST) {
    printf("Not a list\n");
    exit(1);
  }
  return obj->list;
}

HashMap *as_map(Object *obj){
  if(obj->type != OBJECT_MAP) {
    printf("Not a map\n");
    exit(1);
  }
  return obj->map;
}

typedef enum {
  TOKEN_KEYWORD,
  TOKEN_NUMBER,
  TOKEN_STRING,
  TOKEN_BOOLEAN,
  TOKEN_NULL,
  TOKEN_LEFT_BRACKET,
  TOKEN_RIGHT_BRACKET,
  TOKEN_LEFT_BRACE,
  TOKEN_RIGHT_BRACE,
  TOKEN_COLON,
  TOKEN_COMMA,
  TOKEN_EOF,
  TOKEN_UNKNOWN,
} TokenType;

typedef struct {
  TokenType type;
  char *start;
  size_t length;
  int line, col;
} Token; 

typedef struct {
  Token *data;
  size_t cap;
  size_t count;
} Tokens;

typedef enum {
  JSON_MAP,
  JSON_LIST,
  JSON_BASE
} JsonState;

typedef struct {
  JsonState *data;
  size_t cap;
  size_t count;
} JsonStack;

JsonStack *new_json_stack(size_t cap){
  JsonStack *stack = malloc(sizeof(*stack));
  stack->data = malloc(cap * sizeof(*stack->data));
  stack->cap = cap;
  stack->count = 0;
  return stack;
}

void stack_push(JsonStack *stack, JsonState state){
  if(stack->count >= stack->cap) grow_da(stack, 2);
  stack->data[stack->count++] = state;
}

JsonState stack_pop(JsonStack *stack){
  if(stack->count < 1) return JSON_BASE;
  stack->count--;
  return stack->data[stack->count];
}

bool stack_check_top(JsonStack *stack, JsonState state){
  if(stack->count < 1) return state == JSON_BASE;
  return stack->data[stack->count - 1] == state;
}

typedef struct {
  const char *file_path;
  char *content;
  char *start;
  char *current;
  Tokens tokens;
  Token *current_token;
  int line, col;
  JsonStack *stack;
  bool had_error;
} Json;

Object *new_object(ObjectType type){
  Object *obj = malloc(sizeof(Object));
  obj->type = type;
  return obj;
}

List *new_list(size_t cap){
  List *list = malloc(sizeof(List));
  list->data = malloc(sizeof(Object) * cap);
  list->cap = cap;
  list->count = 0;
}

Object *list_object(List *list){
  Object *obj = new_object(OBJECT_LIST);
  obj->list = list;
  return obj;
}

Object *string_to_object(String *str){
  Object *obj = new_object(OBJECT_STRING);
  obj->string = str;
  return obj;
}

Object *number_object(double number){
  Object *obj = new_object(OBJECT_NUMBER);
  obj->number = number;
  return obj;
}

Object *boolean_object(bool boolean){
  Object *obj = new_object(OBJECT_BOOLEAN);
  obj->boolean = boolean;
  return obj;
}

HashMap *new_hashmap(size_t cap){
  HashMap *map = malloc(sizeof(HashMap));
  map->data = malloc(sizeof(KeyValue) * cap);
  memset(map->data, 0, sizeof(KeyValue) * cap);
  map->count = 0;
  map->cap = cap;
  return map;
}

void free_map(HashMap **map){
  if(!map || !(*map)) return;
  free((*map)->data);
  free(*map);
  *map = NULL;
}

void free_list(List **list){
  if(!list || !(*list)) return;
  free((*list)->data);
  free(*list);
  *list = NULL;
}

Object *map_object(HashMap *map){
  Object *obj = new_object(OBJECT_MAP);
  obj->map = map;
  return obj;
}

char *read_entire_file(const char *file_path){
  FILE *file = fopen(file_path, "rb");
  if(!file){
    fprintf(stderr, "Coudn't read file '%s'\n", file_path);
    return NULL;
  }
  if(fseek(file, 0, SEEK_END) != 0){
    fclose(file);
    return NULL;
  }
  long size = ftell(file);
  if(size < 0){
    fclose(file);
    return NULL;
  }
  rewind(file);

  size_t u_size = (size_t)size;
  char *buffer = malloc(u_size + 1);
  if(!buffer){
    fprintf(stderr, "Coudn't allocate enough memory.\n");
    fclose(file);
    return NULL;
  }

  size_t bytes_read = fread(buffer, 1, u_size, file);
  fclose(file);

  if(bytes_read != u_size){
    free(buffer);
    return NULL;
  }

  buffer[u_size] = 0;
  return buffer;
}

String *new_string(size_t cap) {
  String *str = malloc(sizeof(String));
  str->data = malloc(sizeof(char) * cap);
  str->cap = cap;
  str->count = 0;
  return str;
}


void string_append(String *str, char c){
  da_append(str, c);
  str->data[str->count] = 0;
}

void string_nappend(String *str, char *src, size_t len){
  string_add_text(str, src, len);
  str->data[str->count] = 0;
}

String *string_concat(String *str1, String *str2){
  String *result = new_string(str1->count + str2->count + 1);
  string_nappend(result, str1->data, str1->count);
  string_nappend(result, str2->data, str2->count);
  result->data[result->count] = 0;
  return result;
}


void free_string(String **str){
  if(!str || !(*str)) return;
  free((*str)->data);
  free(*str);
  *str = NULL;
}

String *get_line_from_text(char *src, int num_line){
  String *line = new_string(10);
  size_t i = 0, line_number = 1;
  for(; src[i] != 0; i++){
    if(line_number == num_line) break;
    if(src[i] == '\n') line_number++;
  }
  size_t start = i;
  for(; src[i] != 0 && src[i] != '\n'; i++);
  string_add_text(line, &src[start], i - start);
  return line;
}


bool is_at_end(Json *json){
  return *json->current == 0;
}

char *peek(Json *json){
  if(!is_at_end(json)) return &json->current[1];
}

void advance(Json *json){
  if(!is_at_end(json)) {
    json->current++;
    json->col++;
  }
}

void skip_white_space(Json *json){
  for(;;){
    if(is_at_end(json)) break;
    switch(*json->current){
      case ' ':
      case '\r':
      case '\t':
        advance(json);
        break;
      case '\n':
        json->line++;
        json->col = 1;
        advance(json);
        break;
      default: return;
    }
  }
}

void init_tokens(Tokens *tokens){
  tokens->data = NULL;
  tokens->cap = 0;
  tokens->count = 0;
}

bool strings_equal(String *str1, String *str2) {
  size_t i = 0;
  for(; i < str1->count; i++) {
    if(str1->data[i] != str2->data[i]) return false;
  }
  return i == str2->count;
}

char *to_chars(String *str){
  str->data[str->count] = 0;
  return str->data;
}

String *to_string(const char *src){
  if(!src) return NULL;
  size_t len = strlen(src);
  String *str = new_string(len + 1);
  memcpy(str->data, src, (size_t)len);
  str->data[len] = 0;
  str->count = len;
}

Object *string_object(const char *str){
  Object *obj = new_object(OBJECT_STRING);
  obj->string = to_string(str);
  return obj;
}

Object *null_object(){
  Object *obj = new_object(OBJECT_NULL);
  return obj;
}

String *to_nstring(char *src, size_t len){
  String *str = new_string(len + 1);
  memcpy(str->data, src, len);
  str->data[len] = 0;
  str->count = len;
}

void tokens_append(Tokens *tokens, Token item){
  if(tokens->count < 0) tokens->count = 0;
  if(tokens->count >= tokens->cap){
    size_t new_cap = tokens->cap < 1 ? 8 : tokens->cap * 2;
    void *temp = realloc(tokens->data, sizeof(Token) * new_cap);
    if(!temp){
      fprintf(stderr, "Coudn't reallocate enough memory.\n");
      exit(1);
    }
    tokens->data = temp;
    tokens->cap = new_cap;
  }
  tokens->data[tokens->count++] = item;
}

Token *make_string_token(char *start, size_t len, int line, int col){
  Token *token = malloc(sizeof(Token));
  token->type = TOKEN_STRING;
  token->start = to_nstring(start, len)->data;
  token->length = len;
  token->line = line;
  token->col = col;
}

Token make_token(Json *json, TokenType type, size_t len){
  Token token = {
    .type = type,
    .start = json->start,
    .length = len > 0 ? len : 1,
    .line = json->line,
    .col = json->col
  };
  return token;
}

int get_digit_count(int number){
  int count = 1;
  for(int i = number; i > 0; i /= 10) count++;
  return count > 1 ? (count - 1) : count;
}

void error(Json *json, int line, int col, const char *format, ...){
#define RED   "\x1b[31m"
#define RESET "\x1b[0m"

  if(!json) return;
  va_list args;
  va_start(args, format);
  json->had_error = true;
  int num_digits = get_digit_count(line);
  String *line_str = get_line_from_text(json->content, line);

  fprintf(stderr, "\n");
  if(json->file_path) {
    fprintf(stderr, " %s:%d", json->file_path, line);
    if(col > 0) fprintf(stderr, ":%d:", col);
  }
  fprintf(stderr, " %sJson error: %s", RED, RESET);

  vfprintf(stderr, format, args);

  fprintf(stderr, "\n");
  if(json->file_path) {
    fprintf(stderr, "\n");
    for(int i = 0; i < num_digits + 3; i++) fprintf(stderr, " ");
    fprintf(stderr, "|\n");
    fprintf(stderr, "  %d |", line);
    fprintf(
      stderr, "%.*s\n",
      line_str->count, line_str->data, json->file_path, line, col
    );
    for(int i = 0; i < num_digits + 3; i++) fprintf(stderr, " ");
    fprintf(stderr, "|");
    if(col > 0) col--;
    for(size_t i = 0; i < col; i++) fprintf(stderr, " ");
    if(col > 0) fprintf(stderr, "%s^%s", RED, RESET);
    fprintf(stderr, "\n");
  }
  fprintf(stderr, "\n");

  va_end(args);
  exit(1);
#undef RED
#undef RESET
}

void begin_map(Json *json){
  stack_push(json->stack, JSON_MAP);
}

void begin_list(Json *json){
  stack_push(json->stack, JSON_LIST);
}

void end_map(Json *json){
  stack_pop(json->stack);
}

void end_list(Json *json){
  stack_pop(json->stack);
}

bool in_map(Json *json){
  return stack_check_top(json->stack, JSON_MAP);
}

bool in_list(Json *json){
  return stack_check_top(json->stack, JSON_LIST);
}

bool is_escape_code(char c){
  return c == '"' || c == '\\' || c == '/' ||
         c == 'b' || c == 'f' || c == 'n' ||
         c == 'r' || c == 't';
}

int hex_nibble(unsigned char c){
  if(c >= '0' && c <= '9') return c - '0';
  if(c >= 'a' && c <= 'z') return 10 + (c - 'a');
  if(c >= 'A' && c <= 'Z') return 10 + (c - 'A');
  return -1;
}

bool is_surrogate(uint32_t value){
  return value >= 0xD800 && value <= 0xDFFF;
}

bool is_high_surrogate(uint32_t value){
  return value >= 0xD800 && value <= 0xDBFF;
}

uint32_t hex_str_to_uint32_t(char *hex, int *count){
  *count = 4;
  while(*hex == '0') { hex++; (*count)--; }
  uint32_t cp = hex_nibble(hex[0]);
  for(int i = 1; i < *count; i++){
    int nibble = hex_nibble(hex[i]);
    cp = (cp << 4) | nibble; 
  }
  return cp;
}

char *uint32_t_to_utf8(uint32_t cp, int *bytes_count){
  int bits_needed = 0;
  uint32_t temp = cp;
  while(temp > 0) { temp >>= 1; bits_needed++; }
  int bytes_needed = 
    bits_needed <= 7 ? 1 : bits_needed <= 11 ?
    2 : bits_needed <= 16 ? 3 : 4;
  *bytes_count = bytes_needed;
  char *buffer = calloc(bytes_needed, sizeof(char));
  if(bytes_needed < 2) {
    buffer[0] = buffer[0] | cp;
  }else {
    int utf8_bits = (bytes_needed - 1) * 6 + (7 - bytes_needed); 
    int shift_value = (utf8_bits + bytes_needed - 7);
    buffer[0] |= cp >> shift_value;
    buffer[0] |= (0xff >> (8 - bytes_needed)) << (8 - bytes_needed);
    for(int i = 1; i < bytes_needed; i++){
      shift_value -= 6;
      buffer[i] |= cp >> shift_value;
      buffer[i] &= 0x3f;
      buffer[i] |= 0x80;
    }
  }
 return buffer;
}

bool is_valid_hex(char *opt_hex){
  for(int i = 0; i < 4; i++){
    char c = opt_hex[i];
    if((c < '0' || c > '9') && (c < 'a' || c > 'f') && (c < 'A' || c > 'F'))
      return false;
  }
  return true;
}

bool check(Json *json, char c){
  return *json->current == c;
}

bool match(Json *json, char c){
  if(*json->current == c){
    advance(json);
    return true;
  }
  return false;
}

char *escape_string(char *str, size_t len){
  String *out = new_string(len);
  for(size_t i = 0; i < len; i++){
    char curr = str[i];
    switch(curr){
      case '"':
        string_add_text(out, "\\\"", 2); break;
      case '\n':
        string_add_text(out, "\\n", 2); break;
      case '\\':
        string_add_text(out, "\\\\", 2); break;
      case '\b': 
        string_add_text(out, "\\b", 2); break;
      case '\f': 
        string_add_text(out, "\\f", 2); break;
      case '\r':
        string_add_text(out, "\\r", 2); break;
      case '\t':
        string_add_text(out, "\\t", 2); break;
      default :
        da_append(out, curr);
    }
  }
  out->data[out->count] = 0;
  return out->data;
}

char *resolve_json_string(Json *json, char *str, size_t len, size_t *out_len){
  char *result = malloc(sizeof(char) * len + 1);
  size_t result_index = 0;
  for(size_t i = 0; i < len; i++){
    char curr = str[i];
    char next = i < len - 1 ? str[i + 1] : '\0';
    if(curr == '\\'){
      switch(next){
        case '"' : 
        case '\\': 
        case '/' : 
          result[result_index++] = next;
          i++;
          break;
        case 'b' :
          result[result_index++] = '\b';
          i++;
          break;
        case 'f' :
          result[result_index++] = '\f';
          i++;
          break;
        case 'n' :
          result[result_index++] = '\n';
          i++;
          break;
        case 'r' :
          result[result_index++] = '\r';
          i++;
          break;
        case 't' :
          result[result_index++] = '\t';
          i++;
          break;
        case 'u' : {
          int consumed = 1;
          if(i >= len - 5){
            error(json, 0, 0, "Invalid Unicode.");
            return NULL;
          }
          char *utf8;
          int count = 0;
          uint32_t val = hex_str_to_uint32_t(&str[i + 2], &count);
          consumed += 4;
          if(is_surrogate(val)){
            if(
              !is_high_surrogate(val) ||
              i >= len - (consumed + 6) || 
              strncmp(&str[i + 6], "\\u", 2)
            ){
              error(json,0, 0, "Invalid Unicode.");
              return NULL;
            }
            consumed += 6;
            val -= 0xD800;
            char hex[5];
            snprintf(hex, sizeof(hex), "%04x", val);
            val = hex_str_to_uint32_t(hex, &count);
            uint32_t val2 = hex_str_to_uint32_t(&str[i + 8], &count);
            if(!is_surrogate(val2) || is_high_surrogate(val2)){
              error(json,0, 0, "Invalid Unicode.");
              return NULL;
            }
            val2 -= 0xDC00;
            val = hex_str_to_uint32_t(hex, &count);
            snprintf(hex, sizeof(hex), "%04x", val2);
            val2 = hex_str_to_uint32_t(hex, &count);
            val <<= 10;
            val |= val2;
            val += 0x10000;
          }
          int bytes_count = 0;
          utf8 = uint32_t_to_utf8(val, &bytes_count);
          memcpy(&result[result_index], utf8, bytes_count);
          result_index += bytes_count;
          i += consumed;
        }
      }
    }else {
      result[result_index++] = curr;
    }
  }
  if(out_len) *out_len = result_index;
  result[result_index] = 0;
  return result;
}

void consume(Json *json, char c, const char *err){
  if(!match(json, c)){
    error(json,0, 0, err);
  }
}

bool consume_word(Json *json, const char *word, const char *err){
  size_t len = strlen(word);
  for(size_t i = 0; i < len; i++){
    if(json->current[i] != word[i]){
      error(json,0, 0, err);
      return false;
    }
  }
  json->current += len - 1;
  return true;
}

Token *string(Json *json){
  for(;;){
    char curr = json->current[0];
    char prev = json->current[-1];
    char next = json->current[1];
    if(curr == '\n') break;
    if(curr == '"' && prev != '\\') break;
    if(curr == '\\' && prev != curr) {
      if(next == 'u'){
        if(!is_valid_hex(&json->current[2])){
          error(json,0, 0, "Invalid Unicode.");
          return NULL;
        }
        else json->current += 5;
      }
      else if(!is_escape_code(next)){
        error(json,0, 0, "Unrecognized escpae sequence.");
        return NULL;
      }
    }
    if(is_at_end(json)) break;
    advance(json);
  } 
  consume(json, '"', "Unterminated string.");

  size_t len = 0; ;
  char *result = resolve_json_string(
    json, json->start, json->current - json->start -1, &len
  );

  Token *token = make_string_token(result, len, json->line, json->col);
  return token;;
}

bool is_digit(char c){ return c >= '0' && c <= '9'; }

bool number(Json *json, Token *token){
  while(!is_at_end(json) && is_digit(json->current[1])){
    advance(json);
  }
  if(json->current[1] == '.'){
    advance(json);
    while(!is_at_end(json) && is_digit(json->current[1])){
      advance(json);
    }
  }
  if(json->current[1] == 'e' || json->current[1] == 'E'){
    advance(json);
    if(json->current[1] != '+' && json->current[1] != '-'){
      error(json,0, 0, "Expected exponent sign (+/-).");
      return false;
    }
    advance(json);
    if(!is_digit(json->current[1])){
      error(json,0, 0, "Expected exponent.");
      return false;
    }
    advance(json);
    while(!is_at_end(json) && is_digit(json->current[1])){
      advance(json);
    }
  }
  advance(json);
  size_t len = json->current - json->start;
  *token = make_token(json, TOKEN_NUMBER, len);
  return true;
}

void scan_tokens(Json *json){
  void emit_token(TokenType type, size_t len){
    tokens_append(&json->tokens, make_token(json, type, len));
    json->start = json->current;
  }
  for(;;){
    skip_white_space(json);
    if(is_at_end(json)) {
      emit_token(TOKEN_EOF, 0);
      return;
    } 
    Token token;
    bool is_valid;
    json->start = json->current;
    char c = *json->current;
    if(c == '-' || is_digit(c)){
     is_valid = number(json, &token);
     if(!is_valid) return;
     tokens_append(&json->tokens, token);
     continue;
    }
    if(match(json, '"')){
     json->start = json->current;
     Token *str_token = string(json);
     if(!str_token) return;
     tokens_append(&json->tokens, *str_token);
     continue;
    }
    switch(c){
      case '{': emit_token(TOKEN_LEFT_BRACE, 1); break;
      case '}': emit_token(TOKEN_RIGHT_BRACE, 1); break;
      case '[': emit_token(TOKEN_LEFT_BRACKET, 1); break;
      case ']': emit_token(TOKEN_RIGHT_BRACKET, 1); break;
      case ':': emit_token(TOKEN_COLON, 1); break;
      case ',': emit_token(TOKEN_COMMA, 1); break;
      case 't':
        is_valid = consume_word(json, "true", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_BOOLEAN, 4);
        break;
      case 'f':
        is_valid = consume_word(json, "false", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_BOOLEAN, 5);
        break;
      case 'n':
        is_valid = consume_word(json, "null", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_NULL, 4);
        break;
      default : 
        emit_token(TOKEN_UNKNOWN, 0);
        error(json, json->line, json->col < 2 ? 1 : json->col - 1, "Invalid json.");
        return;
    }
    advance(json);
  }
}

Token *next(Json *json, int distance){
  if(json->tokens.count <= distance) return NULL;
  if(json->current_token) return &json->current_token[distance]; 
  return json->tokens.data;
}

bool is_last_token(Json *json){
  return next(json, 1)->type == TOKEN_EOF; 
}

void token_advance(Json *json){
  if(!is_last_token(json)) {
    json->current_token = next(json, 1);
  } 
}

Token *previous_token(Json *json){
  if(json->current_token != json->tokens.data){
    return &json->current_token[-1];
  }
  return NULL;
}

Token *current(Json *json){
  return json->current_token;
}

bool consume_token(Json *json, TokenType type, const char *err){
  if(next(json, 1)->type == type){
    token_advance(json);
    return true;
  }
  Token *n = next(json, 1);
  error(json, n->line, n->col, err);
  return false;
}

bool check_token(Json *json, TokenType type, int distance){
  Token * n = next(json, distance);
  return n && n->type == type;
}

uint32_t hash(String *str){
  uint32_t result = 0;
  for(size_t i = 0; i < str->count; i++) {
    result = result * 33 + (uint8_t)str->data[i];
  }
  return result;
}

uint32_t hashmap_put(HashMap **map, String *key, Object *obj) {
  if((*map)->count > 0.7 * (*map)->cap){
    HashMap *new_map = new_hashmap((*map)->cap * 2);

    for(size_t i = 0; i < (*map)->cap; i++){
      if((*map)->data[i].is_occupied) {
        hashmap_put(&new_map, (*map)->data[i].key, (*map)->data[i].value);
      }
    }
    free_map(map);
    (*map) = new_map;
  }
  
  uint32_t h = hash(key) % (*map)->cap;
  for(; (*map)->data[h].is_occupied && !strings_equal((*map)->data[h].key, key);){
    h = (h + 1) % (*map)->cap;
  }
  if(!(*map)->data[h].is_occupied) (*map)->count++;
  (*map)->data[h].key = key;
  (*map)->data[h].value = obj;
  (*map)->data[h].is_occupied = true;
  return h;
}

void hashmap_delete(HashMap *map, String *key) {
  uint32_t h = hash(key) % map->cap;
  for(; map->data[h].is_occupied && !strings_equal(map->data[h].key, key);){
    h = (h + 1) % map->cap;
  }
  if(map->data[h].is_occupied){
    memset(&map->data[h], 0, sizeof(KeyValue));
  }
}

Object *hashmap_get(HashMap *map, String *key) {
  if(!map) return NULL;
  uint32_t h = hash(key) % map->cap;
  for(; map->data[h].is_occupied && !strings_equal(map->data[h].key, key);){
    h = (h + 1) % map->cap;
  }
  if(map->data[h].is_occupied) return map->data[h].value;
  return NULL;
}

void assert_is_map(Object *obj){
  if(!is_map(obj)) {
    printf("Invalid Object type, obj.type != OBJECT_MAP\n");
    exit(1);
  }
}

bool object_has_key(Object *obj, const char *key) {
  assert_is_map(obj);
  return map_has_key(obj->map, key);
}

bool map_has_key(HashMap *map, const char *key) {
  uint32_t h = hash(to_string(key)) % map->cap;
  for(; map->data[h].is_occupied && 
    !strings_equal(map->data[h].key, to_string(key));
  ){
    h = (h + 1) % map->cap;
  }
  return map->data[h].is_occupied;
}

void map_put(HashMap *map, const char *key, Object *value) {
  hashmap_put(&map, to_string(key), value);
}

void object_put(Object *obj, const char *key, Object *value) {
  assert_is_map(obj);
  hashmap_put(&obj->map, to_string(key), value);
}

Object *map_get(HashMap *map, const char *key) {
  return hashmap_get(map, to_string(key));
}

Object *object_get(Object *obj, const char *key) {
  assert_is_map(obj);
  return hashmap_get(obj->map, to_string(key));
}

void map_delete(HashMap *map, const char *key){
  hashmap_delete(map, to_string(key));
}

void object_delete(Object *obj, const char *key){
  assert_is_map(obj);
  hashmap_delete(obj->map, to_string(key));
}

void list_append(List *list, Object *item) {
  da_append(list, *item);
}

void list_remove(List *list, size_t index) {
  if(index < list->count){
    memmove(
      &list->data[index], &list->data[index + 1],
      (list->count - index - 1) * sizeof(*list->data)
    );
    list->count--;
  }
}

void list_add(List *list, Object *obj, size_t index) {
  if(index >= list->count){
    printf("Index out of bound.\n");
    exit(1);
  }
  if(list->count >= list->cap) grow_da(list, 2);
  memmove(
    &list->data[index + 1], &list->data[index],
    (list->count - index) * sizeof(*list->data)
  );
  list->data[index] = *obj;
  list->count++;
}

Object list_get(List *list, size_t index) {
  if(index >= list->count){
    printf("Index out of bound.\n");
    exit(1);
  }
  return list->data[index];
}

void advance_until(Json *json, TokenType type) {
  while(!is_last_token(json) && next(json, 1)->type != type)
    token_advance(json);
}

Object *json_object(Json *json){

  if(current(json) && current(json)->type == TOKEN_LEFT_BRACE){
    if(next(json, 1)->type == TOKEN_RIGHT_BRACE) return NULL;
    HashMap *map = new_hashmap(10);
    bool is_first_kv = true;
    do {
      if(!is_first_kv) {
        if(check_token(json, TOKEN_STRING, 2)) token_advance(json);
      } 

      consume_token(json, TOKEN_STRING, "Extra comma at end of the Object");

      String *key = to_nstring(current(json)->start, current(json)->length);

      consume_token(json, TOKEN_COLON, "Expected colon ':'.");

      Object *value = json_object(json);

      Token *prev = previous_token(json);
      if(!value){
        error(json, prev->line, prev->col, "Expected value for \"%s\".", key->data);
        advance_until(json, TOKEN_RIGHT_BRACE);
        return NULL;
      }

      hashmap_put(&map, key, value);

      if(check_token(json, TOKEN_RIGHT_BRACE, 1)) break;

      if(is_first_kv) is_first_kv = false;

    }while(check_token(json, TOKEN_COMMA, 1));
    return map_object(map);
  }

  switch(next(json, 1)->type){

    case TOKEN_STRING :
      if(!in_map(json) && !in_list(json)) {
        if(next(json, 2)-> type != TOKEN_EOF){
          error(
            json, next(json, 1)->line, 0,
            // json, next(json, 1)->line, next(json, 1)->col,
            "Object members need to be wrapped in braces '{}'."
          );
          return NULL;
        }
      }
      token_advance(json);
      String *str = to_nstring(current(json)->start, current(json)->length);
      return string_to_object(str);

    case TOKEN_NUMBER :
      token_advance(json);
      double value = strtod(current(json)->start, NULL);
      return number_object(value);
    
    case TOKEN_BOOLEAN : 
      token_advance(json);
      /*  "true" => 4 / "false" => 5, Albert Einstein.  */
      return boolean_object(current(json)->length == 4); 

    case TOKEN_NULL :
      token_advance(json);
      return new_object(OBJECT_NULL);

    case TOKEN_LEFT_BRACE :
      token_advance(json);
      begin_map(json);
      Object *obj = json_object(json);
      if(json->had_error) return NULL;
      if(obj == NULL){ 
        obj = map_object(NULL);
      }
      if(!in_map(json)) return NULL;
      if(!check_token(json, TOKEN_RIGHT_BRACE, 1)){
        if(check_token(json, TOKEN_STRING, 1)){
          error(
            json, current(json)->line, current(json)->col,
            "Expected comma between object members."
          );
        }else {
          Token *curr = current(json);
          error(json, curr->line, curr->col, "Expected closing brace '}'.");
        }
        token_advance(json);
        return NULL;
      }
      token_advance(json);
      end_map(json);
      return obj;

    case TOKEN_RIGHT_BRACKET : break;

    case TOKEN_RIGHT_BRACE : 
      if(!in_map(json)) 
        error(json, next(json, 1)->line, next(json, 1)->col, "Extra closing brace '}'.");
      break;

    case TOKEN_LEFT_BRACKET :
      token_advance(json);
      begin_list(json);
      List *list = new_list(2);
      bool is_first_item = true;
      do {
        if(!is_first_item && !check_token(json, TOKEN_RIGHT_BRACKET, 2)){
          token_advance(json);
        }

        Object *item = json_object(json);
        if(json->had_error)  {
          end_list(json);
          return NULL;
        }
        if(!item) break;
        da_append(list, *item);
        if(is_first_item) is_first_item = false;
      } while(check_token(json, TOKEN_COMMA, 1));

      if(!in_list(json)) return NULL;

      Token *next_t = next(json, 1);
      if(next_t->type != TOKEN_RIGHT_BRACKET){
        if(next_t->type == TOKEN_COMMA){
          if(current(json)->type == TOKEN_LEFT_BRACKET) {
            error(json, next_t->line, next_t->col, "Comma at beginning of the list.");
          }else {
            if(next(json, 2)->type == TOKEN_RIGHT_BRACKET) {
              error(json, next_t->line, next_t->col, "Extra comma at end of the list.");
            }
            error(json, next_t->line, next_t->col, "More than one comma between 2 items.");
          }
        }else if(next(json, 2)->type == TOKEN_RIGHT_BRACKET) {
          error(json, current(json)->line, current(json)->col, "Expected comma ','.");
        }
      }

      consume_token(json, TOKEN_RIGHT_BRACKET, "Expected closing bracket ']'.");
      end_list(json);
      return list_object(list);
      break;

    default: return NULL;
  }
  
  return NULL;
}

void sprint_pad(String *str, int pad, Format *format){
  if(format == NULL){
    format = &(Format){
      .spaces_for_tabs = true,
      .tab_size = 4
    };
  }
  for(int i = 0; i < pad; i++){
    if(format->spaces_for_tabs){
      for(int j = 0; j < format->tab_size; j++){
        string_add_text(str, " ", 1);
      }
    }else {
      string_add_text(str, "\t", 1);
    }
  }
}

void free_object(Object **object){
  if(!*object) return;

  Object *obj = *object;

  switch(obj->type) {
    case OBJECT_STRING : 
      free_string(&obj->string);
      break;

    case OBJECT_MAP : 
      free_map(&obj->map);
      break;

    case OBJECT_LIST :
      free_list(&obj->list);
      break;

    default : break;
  }

  free(*object);
  *object = NULL;
}

void sprint_object(Object *obj, String *str, int pad, Format *format){
  if(!obj) return;

  switch(obj->type) {
    case OBJECT_NULL : 
      string_add_text(str, "null", 4); break;

    case OBJECT_NUMBER : 
      char buff[512];
      double num = obj->number;
      int written = snprintf(
        buff, sizeof(buff), num == floor(num) ? "%g" : "%.2f", num
      );
      string_add_text(str, buff, written);
      break;

    case OBJECT_BOOLEAN : 
      string_add_text(str, obj->boolean ? "true" : "false", obj->boolean ? 4 : 5);
      break;

    case OBJECT_STRING : 
      char *escaped = escape_string(obj->string->data, obj->string->count);
      string_add_text(str, "\"", 1);
      string_add_text(str, escaped, strlen(escaped));
      string_add_text(str, "\"", 1);
      break;

    case OBJECT_MAP : 
      HashMap *map = obj->map;
      string_add_text(str, "{", 1);
      if(map) {
        pad++;
        string_add_text(str, "\n", 1);
        bool found_occupied = false;
        for(size_t i = 0; i < map->cap; i++){
          if(map->data[i].is_occupied){
            if(found_occupied ) string_add_text(str, ",\n", 2);
            KeyValue kv = map->data[i];
            sprint_pad(str, pad, format);
            string_add_text(str, "\"", 1);
            string_add_text(str, kv.key->data, kv.key->count);
            string_add_text(str, "\": ", 3);
            sprint_object(kv.value, str, pad, format);

            found_occupied = true;
          }
        }
        pad--;
        string_add_text(str, "\n", 1);
        sprint_pad(str, pad, format);
      }
      string_add_text(str, "}", 1);
      break;

    case OBJECT_LIST :
      string_add_text(str, "[", 1);
      if(obj->list->count) {
        string_add_text(str, "\n", 1);
        pad++;
        for(size_t i = 0; i < obj->list->count; i++){
          Object o = obj->list->data[i];
          sprint_pad(str, pad, format);
          sprint_object(&o, str, pad, format);
          if(i < obj->list->count - 1) string_add_text(str, ",", 1);
          string_add_text(str, "\n", 1);
        }
        pad--;
        sprint_pad(str, pad, format);
      }
      string_add_text(str, "]", 1);
    break;
  }
}

void print_object(Object *obj, Format *format) {
  if(!obj) {
    printf("Object is NULL\n");
    return;
  } 
  String *str = new_string(10);
  sprint_object(obj, str, 0, format);
  str->data[str->count] = 0;
  printf("%s\n", str->data);
}

Object *parse_json(char *src) {
  if(!src) exit(1);

  Json json = {
    .file_path = NULL,
    .content = src,
    .start = src,
    .current = src,
    .tokens = {0},
    .current_token = NULL,
    .line = 1, .col = 1, 
    .stack = new_json_stack(2),
    .had_error = false
  };

  init_tokens(&json.tokens);
  scan_tokens(&json);

  if(json.tokens.count < 2){
    error(&json, 1, 1, "Empty json");
  }

  Object *obj = json_object(&json);

  if(!is_last_token(&json)) {
    error(&json, next(&json, 1)->line, 0, "Invalid end of json.");
  }

  return obj;
}

Object *parse_json_file(const char *file_path){
  char *src = read_entire_file(file_path);

  if(!src) exit(1);

  Json json = {
    .file_path = file_path,
    .content = src,
    .start = src,
    .current = src,
    .tokens = {0},
    .current_token = NULL,
    .line = 1, .col = 1, 
    .stack = new_json_stack(2),
    .had_error = false
  };

  init_tokens(&json.tokens);
  scan_tokens(&json);

  if(json.tokens.count < 2){
    error(&json, 1, 1, "Empty json");
  }

  Object *obj = json_object(&json);

  if(!is_last_token(&json)) {
    error(&json, next(&json, 1)->line, 0, "Invalid end of json.");
  }

  return obj;
}

char *object_to_string(Object *obj, Format *format, size_t *length){
  String *str = new_string(256);
  sprint_object(obj, str, 0, format);
  str->data[str->count] = 0;
  if(length != NULL) *length = str->count;
  return str->data;
}

bool write_json_object_file(Object *obj, const char *file_path, Format *format){
  FILE *file = fopen(file_path, "wb");
  if(!file){
    fprintf(stderr, "Coudn't open file '%s'\n", file_path);
    return false;
  }

  size_t length = 0;
  char *data = object_to_string(obj, format, &length);

  size_t written = fwrite(data, sizeof(char), length, file);

  if(written != length) {
    fprintf(stderr, "Failed to write to file '%s'\n", file_path);
    return false;
  }

  fclose(file);
  return true;
}

/* ==================================================================== */ 

#endif /* JSON_IMPLEMENTATION */

#endif /* JSON_H */
