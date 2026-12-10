#ifndef JSON_H
#define JSON_H

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  const char *file_path;
  char *start;
  char *current;
  int line, col;
  bool had_error;
} Lexer;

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

typedef struct {} JSON;

JSON *parse_json_file(const char *file_path);

#ifdef JSON_IMPLEMENTATION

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

bool is_at_end(Lexer *lexer){
  return lexer->current[1] == 0;
}

char *peek(Lexer *lexer){
  if(!is_at_end(lexer)) return &lexer->current[1];
}

void advance(Lexer *lexer){
  if(!is_at_end(lexer)) {
    lexer->current++;
    lexer->col++;
  }
}

void skip_white_space(Lexer *lexer){
  for(;;){
    if(is_at_end(lexer)) break;
    switch(*lexer->current){
      case ' ':
      case '\r':
      case '\t':
        advance(lexer);
        break;
      case '\n':
        lexer->line++;
        lexer->col = 1;
        advance(lexer);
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

Token make_token(Lexer *lexer, TokenType type, int len){
  Token token = {
    .type = type,
    .start = lexer->start,
    .length = len > 0 ? len : 1,
    .line = lexer->line,
    .col = lexer->col
  };
  return token;
}

void error(Lexer *lexer, const char *msg){
  fprintf(
    stderr, "JSON Error :\n  %s:%d:%d: %s\n",
    lexer->file_path, lexer->line, lexer->col, msg);
  lexer->had_error = true;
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

bool check(Lexer *lexer, char c){
  return *lexer->current == c;
}

bool match(Lexer *lexer, char c){
  if(*lexer->current == c){
    advance(lexer);
    return true;
  }
  return false;
}

char *resolve_json_string(Lexer *lexer, char *str, int len, int *out_len){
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
            error(lexer, "Invalid Unicode.");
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
              error(lexer, "Invalid Unicode.");
              return NULL;
            }
            consumed += 6;
            val -= 0xD800;
            char hex[5];
            snprintf(hex, sizeof(hex), "%04x", val);
            val = hex_str_to_uint32_t(hex, &count);
            uint32_t val2 = hex_str_to_uint32_t(&str[i + 8], &count);
            if(!is_surrogate(val2) || is_high_surrogate(val2)){
              error(lexer, "Invalid Unicode.");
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

void consume(Lexer *lexer, char c, const char *err){
  if(!match(lexer, c)){
    error(lexer, err);
  }
}

bool consume_word(Lexer *lexer, const char *word, const char *err){
  int len = strlen(word);
  for(int i = 0; i < len; i++){
    if(lexer->current[i] != word[i]){
      error(lexer, err);
      return false;
    }
  }
  lexer->current += len;
  return true;
}

bool string(Lexer *lexer, Token *token){
  for(;;){
    char curr = lexer->current[0];
    char prev = lexer->current[-1];
    char next = lexer->current[1];
    if(curr == '\n') break;
    if(curr == '"' && prev != '\\') break;
    if(curr == '\\' && prev != curr) {
      if(next == 'u'){
        if(!is_valid_hex(&lexer->current[2])){
          error(lexer, "Invalid Unicode.");
          return false;
        }
        else lexer->current += 5;
      }
      else if(!is_escape_code(next)){
        error(lexer, "Unrecognized escpae sequence.");
        return false;
      }
    }
    if(is_at_end(lexer)) break;
    advance(lexer);
  } 
  consume(lexer, '"', "Unterminated string.");

  int len = 0; ;
  char *result = resolve_json_string(
    lexer, lexer->start, lexer->current - lexer->start -1, &len
  );

  *token = make_token(lexer, TOKEN_STRING, len);
  token-> start = result;

  return true;
}

bool is_digit(char c){ return c >= '0' && c <= '9'; }

bool number(Lexer *lexer, Token *token){
  while(!is_at_end(lexer) && is_digit(lexer->current[1])){
    advance(lexer);
  }
  if(lexer->current[1] == '.'){
    advance(lexer);
    while(!is_at_end(lexer) && is_digit(lexer->current[1])){
      advance(lexer);
    }
  }
  if(lexer->current[1] == 'e' || lexer->current[1] == 'E'){
    advance(lexer);
    if(lexer->current[1] != '+' && lexer->current[1] != '-'){
      error(lexer, "Expected exponent sign (+/-).");
      return false;
    }
    advance(lexer);
    if(!is_digit(lexer->current[1])){
      error(lexer, "Expected exponent.");
      return false;
    }
    advance(lexer);
    while(!is_at_end(lexer) && is_digit(lexer->current[1])){
      advance(lexer);
    }
  }
  advance(lexer);
  int len = lexer->current - lexer->start;
  *token = make_token(lexer, TOKEN_NUMBER, len);
  return true;
}

void scan_tokens(Lexer *lexer, const char *src, Tokens *tokens){
  void emit_token(TokenType type, int len){
    tokens_append(tokens, make_token(lexer, type, len));
    lexer->start = lexer->current;
  }
  for(;;){
    skip_white_space(lexer);
    if(is_at_end(lexer)) {
      emit_token(TOKEN_EOF, 0);
      return;
    } 
    Token token;
    bool is_valid;
    lexer->start = lexer->current;
    char c = *lexer->current;
    if(c == '-' || is_digit(c)){
     is_valid = number(lexer, &token);
     if(!is_valid) return;
     tokens_append(tokens, token);
     continue;
    }
    if(match(lexer, '"')){
     lexer->start = lexer->current;
     is_valid = string(lexer, &token);
     if(!is_valid) return;
     tokens_append(tokens, token);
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
        is_valid = consume_word(lexer, "true", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_BOOLEAN, 4);
        break;
      case 'f':
        is_valid = consume_word(lexer, "false", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_BOOLEAN, 5);
        break;
      case 'n':
        is_valid = consume_word(lexer, "null", "Invalid json value.");
        if(!is_valid) return;
        emit_token(TOKEN_NULL, 4);
        break;
      default : 
        emit_token(TOKEN_UNKNOWN, 0);
        error(lexer, "Invalid json.");
        return;
    }
    advance(lexer);
  }
}

JSON *parse_json_file(const char *file_path){
  char *src = read_entire_file(file_path);
  if(!src) exit(1);
  Lexer lexer = {
    .file_path = file_path,
    .start = src,
    .current = src,
    .line = 1, .col = 1,
    .had_error = false
  };

  Tokens tokens = {0};
  init_tokens(&tokens);
  scan_tokens(&lexer, src, &tokens);
  if(lexer.had_error) exit(1);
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
