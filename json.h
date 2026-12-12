#ifndef JSON_H
#define JSON_H

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct Object Object;

Object *parse_json_file(const char *file_path);







#ifdef JSON_IMPLEMENTATION

#define da_append(arr, i)                                                       \
  do {                                                                          \
    if((arr)->count >= (arr)->cap) {                                            \
      (arr)->cap *= 2;                                                          \
      (arr)->data = realloc((arr)->data, (arr)->cap * sizeof(*(arr)->data));    \
    }                                                                           \
    (arr)->data[(arr)->count++] = (i);                                          \
  }while(0)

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
  int length;
  int line, col;
} Token;

typedef struct {
  Token *data;
  int cap;
  int count;
} Tokens;

typedef struct {
  const char *file_path;
  char *start;
  char *current;
  Tokens tokens;
  Token *current_token;
  int line, col;
  bool had_error;
} Json;

typedef struct {
  char *data;
  int len;
} String;

typedef enum {
  OBJECT_KV_LIST,
  OBJECT_STRING,
  OBJECT_NUMBER,
  OBJECT_BOOLEAN,
  OBJECT_NULL,
  OBJECT_ARRAY,
} ObjectType;

typedef struct {
  Object *data;
  int cap;
  int count;
} ObjectArray;

typedef struct {
  String *key;
  Object *value;
} KeyValue;

typedef struct {
  KeyValue *data;
  int cap;
  int count;
} KeyValueList;

struct Object {
  ObjectType type;
  union {
    KeyValueList *kv_list;
    ObjectArray *array;
    String *string;
    double number;
    bool boolean;
  };
};

Object *new_object(ObjectType type){
  Object *obj = malloc(sizeof(Object));
  obj->type = type;
  return obj;
}

ObjectArray *new_object_array(int cap){
  ObjectArray *arr = malloc(sizeof(ObjectArray));
  arr->data = malloc(sizeof(Object) * cap);
  arr->cap = cap;
  arr->count = 0;
}

Object *object_array_object(ObjectArray *arr){
  Object *obj = new_object(OBJECT_ARRAY);
  obj->array = arr;
  return obj;
}

Object *string_object(String *str){
  Object *obj = new_object(OBJECT_STRING);
  obj->string = str;
  return obj;
}

Object *number_object(double number){
  Object *obj = new_object(OBJECT_NUMBER);
  obj->number = number;
  return obj;
}

Object *boolean_object(int len){
  Object *obj = new_object(OBJECT_BOOLEAN);
  obj->boolean = len == 4; // "true" => 4 / "false" => 5, Albert Einstein.
  return obj;
}

KeyValueList *new_kv_list(size_t cap){
  KeyValueList *list = malloc(sizeof(KeyValueList));
  list->data = malloc(sizeof(KeyValue) * cap);
  list->count = 0;
  list->cap = cap;
  return list;
}

Object *kv_list_object(KeyValueList *list){
  Object *obj = new_object(OBJECT_KV_LIST);
  obj->kv_list = list;
  return obj;
}

/* Object *object_object(Object *object){
  Object *obj = new_object(OBJECT_OBJECT);
  obj->object = object;
  return obj;
} */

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

bool is_at_end(Json *json){
  return json->current[1] == 0;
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

String *to_string(char *src, int len){
  String *str = malloc(sizeof(String));
  str->data = malloc(sizeof(char) * (len + 1));
  memcpy(str->data, src, (size_t)len);
  str->data[len] = 0;
  str->len = len;
}

void tokens_append(Tokens *tokens, Token item){
  if(tokens->count < 0) tokens->count = 0;
  if(tokens->count >= tokens->cap){
    int new_cap = tokens->cap < 1 ? 8 : tokens->cap * 2;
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

Token *make_string_token(char *start, int len, int line, int col){
  Token *token = malloc(sizeof(Token));
  token->type = TOKEN_STRING;
  token->start = to_string(start, len)->data;
  token->length = len;
  token->line = line;
  token->col = col;
}

Token make_token(Json *json, TokenType type, int len){
  Token token = {
    .type = type,
    .start = json->start,
    .length = len > 0 ? len : 1,
    .line = json->line,
    .col = json->col
  };
  return token;
}

void error(Json *json, const char *msg){
  fprintf(
    stderr, "JSON Error :\n  %s:%d:%d: %s\n",
    json->file_path, json->line, json->col, msg);
  json->had_error = true;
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

char *resolve_json_string(Json *json, char *str, int len, int *out_len){
  char *result = malloc(sizeof(char) * len + 1);
  int result_index = 0;
  for(int i = 0; i < len; i++){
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
            error(json, "Invalid Unicode.");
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
              error(json, "Invalid Unicode.");
              return NULL;
            }
            consumed += 6;
            val -= 0xD800;
            char hex[5];
            snprintf(hex, sizeof(hex), "%04x", val);
            val = hex_str_to_uint32_t(hex, &count);
            uint32_t val2 = hex_str_to_uint32_t(&str[i + 8], &count);
            if(!is_surrogate(val2) || is_high_surrogate(val2)){
              error(json, "Invalid Unicode.");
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
  *out_len = result_index;
  result[result_index] = 0;
  return result;
}

void consume(Json *json, char c, const char *err){
  if(!match(json, c)){
    error(json, err);
  }
}

bool consume_word(Json *json, const char *word, const char *err){
  int len = strlen(word);
  for(int i = 0; i < len; i++){
    if(json->current[i] != word[i]){
      error(json, err);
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
          error(json, "Invalid Unicode.");
          return NULL;
        }
        else json->current += 5;
      }
      else if(!is_escape_code(next)){
        error(json, "Unrecognized escpae sequence.");
        return NULL;
      }
    }
    if(is_at_end(json)) break;
    advance(json);
  } 
  consume(json, '"', "Unterminated string.");

  int len = 0; ;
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
      error(json, "Expected exponent sign (+/-).");
      return false;
    }
    advance(json);
    if(!is_digit(json->current[1])){
      error(json, "Expected exponent.");
      return false;
    }
    advance(json);
    while(!is_at_end(json) && is_digit(json->current[1])){
      advance(json);
    }
  }
  advance(json);
  int len = json->current - json->start;
  *token = make_token(json, TOKEN_NUMBER, len);
  return true;
}

void scan_tokens(Json *json){
  void emit_token(TokenType type, int len){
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
        error(json, "Invalid json.");
        return;
    }
    advance(json);
  }
}

Token *next(Json *json){
  if(json->current_token) return &json->current_token[1];
  return json->tokens.data;
}

bool is_last_token(Json *json){
  return next(json)->type == TOKEN_EOF; 
}

void token_advance(Json *json){
  if(!is_last_token(json)) {
    json->current_token = next(json);
  } 
}

Token *previous_token(Json *json){
  if(json->current_token != json->tokens.data){
    return &json->current_token[-1];
  }
  return NULL;
}

bool consume_token(Json *json, TokenType type, const char *err){
  if(next(json)->type == type){
    token_advance(json);
    return true;
  }
  return false;
}

bool check_token(Json *json, TokenType type){
  return next(json)->type == type;
}

Token *current(Json *json){
  return json->current_token;
}

Object *json_object(Json *json){

  if(current(json) && current(json)->type == TOKEN_LEFT_BRACE){
    if(next(json)->type == TOKEN_RIGHT_BRACE) return NULL;
    KeyValueList *list = new_kv_list(2);
    KeyValue kv = {0};
    bool is_first_kv = true;
    int i = 0;
    do {
      if(!is_first_kv) token_advance(json);

      if(!consume_token(json, TOKEN_STRING, "Expected key string.")){
        return NULL;
      }
        
      kv.key = to_string(current(json)->start, current(json)->length);

      if(!consume_token(json, TOKEN_COLON, "Expected ':'.")){
        return NULL;
      }

      kv.value = json_object(json);

      da_append(list, kv);

      if(check_token(json, TOKEN_RIGHT_BRACE)) break;

      if(is_first_kv) is_first_kv = false;

    }while(check_token(json, TOKEN_COMMA));
    return kv_list_object(list);
  }

  switch(next(json)->type){

    case TOKEN_STRING :
      token_advance(json);
      return string_object(to_string(current(json)->start, current(json)->length));

    case TOKEN_NUMBER :
      token_advance(json);
      double value = strtod(current(json)->start, NULL);
      return number_object(value);
    
    case TOKEN_BOOLEAN : 
      token_advance(json);
      return boolean_object(current(json)->length);

    case TOKEN_NULL :
      token_advance(json);
      return new_object(OBJECT_NULL);

    case TOKEN_LEFT_BRACE :
      token_advance(json);
      Object *obj = json_object(json);
      if(obj == NULL){ 
        obj = kv_list_object(NULL);
      }
      if(!consume_token(json, TOKEN_RIGHT_BRACE, "Expected closing brace.")){
        return NULL;
      }
      return obj;
      break;

    case TOKEN_RIGHT_BRACKET : break;

    case TOKEN_LEFT_BRACKET :
      token_advance(json);
      ObjectArray *arr = new_object_array(2);
      bool is_first_item = true;
      do{
        if(!is_first_item) token_advance(json);

        Object *item = json_object(json);
        if(!item) break;
        da_append(arr, *item);
        if(is_first_item) is_first_item = false;
      } while(check_token(json, TOKEN_COMMA));
      if(!consume_token(json, TOKEN_RIGHT_BRACKET, "Expected closing bracket.")){
        return NULL;
      }
      return object_array_object(arr);
      break;

    /* case TOKEN_COLON :
      if(previous->type != TOKEN_STRING){
        error(json, "Expected key string.");
        return obj;
      }
      if(next(json)->type == TOKEN_LEFT_BRACE){} */

    default: return NULL;
  }
  // token_advance(json);
  // }
  
  return NULL;
}

Object *parse_json_file(const char *file_path){
  char *src = read_entire_file(file_path);
  if(!src) exit(1);

  Json json = {
    .file_path = file_path,
    .start = src,
    .current = src,
    .tokens = {0},
    .current_token = NULL,
    .line = 1, .col = 1,
    .had_error = false
  };

  init_tokens(&json.tokens);
  scan_tokens(&json);
  if(json.had_error) exit(1);

  Object *obj = json_object(&json);
#ifdef DEBUG_TOKENS
  for(int i = 0; i < tokens.count; i++){
    TokenType type = tokens.data[i].type;
    if(type != TOKEN_UNKNOWN && type != TOKEN_EOF)
    printf("TOKEN \"%.*s\", type : %d\n", tokens.data[i].length, tokens.data[i].start, type);
  }
#endif
}

#endif

#endif
