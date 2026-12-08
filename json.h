#ifndef JSON_H
#define JSON_H

#include <stdlib.h>
#include <stdbool.h>

typedef struct {
  char *start;
  char *current;
  int line, col;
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
void scan_tokens(Lexer *lexer, const char *src, Tokens *tokens);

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
  static int count = 1;
  count++;
  if(!is_at_end(lexer)) {
    lexer->current++;
    lexer->col++;
  }
}

void skip_white_space(Lexer *lexer){
  for(;;){
    switch(*lexer->current){
      case ' ':
      case '\r':
      case '\t':
        advance(lexer);
        break;
      case '\n':
        lexer->line++;
        lexer->col = 0;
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
    .start = lexer->start + (len > 0),
    .length = len > 0 ? len : 1,
    .line = lexer->line,
    .col = lexer->col
  };
  return token;
}


void scan_tokens(Lexer *lexer, const char *src, Tokens *tokens){
  void emit_token(TokenType type, int len){
    tokens_append(tokens, make_token(lexer, type, len));
    lexer->start = ++lexer->current;
  }
  for(;;){
    if(is_at_end(lexer)) {
      emit_token(TOKEN_EOF, 0);
      break;
    } 
    char c = *lexer->current;
    switch(c){
      case '{': emit_token(TOKEN_LEFT_BRACE, 1); break;
      case '}': emit_token(TOKEN_RIGHT_BRACE, 1); break;
      case '[': emit_token(TOKEN_LEFT_BRACKET, 1); break;
      case ']': emit_token(TOKEN_RIGHT_BRACKET, 1); break;
      case ':': emit_token(TOKEN_COLON, 1); break;
      case ',': emit_token(TOKEN_COMMA, 1); break;
      default : emit_token(TOKEN_UNKNOWN, 0);
    }
    skip_white_space(lexer);
    advance(lexer);
  }
}

JSON *parse_json_file(const char *file_path){
  char *src = read_entire_file(file_path);
  if(!src) exit(1);
  Lexer lexer = {
    .start = src,
    .current = src,
    .line = 1, .col = 1
  };

  Tokens tokens = {0};
  init_tokens(&tokens);
  scan_tokens(&lexer, src, &tokens);
#ifdef DEBUG_TOKENS
  for(int i = 0; i < tokens.count; i++){
    TokenType type = tokens.data[i].type;
    if(type != TOKEN_UNKNOWN && type != TOKEN_EOF)
    printf("TOKEN '%.*s', type : %d\n", tokens.data[i].length, tokens.data[i].start, type);
  }
#endif
}

#endif

#endif
