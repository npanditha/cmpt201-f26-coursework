// Nisal Panditha
// CMPT 201 Lab 11

#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RED "\e[9;31m"
#define GRN "\e[0;32m"
#define CRESET "\e[0m"

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

size_t read_all_bytes(const char *filename, void *buffer, size_t buffer_size) {
  FILE *file = fopen(filename, "rb");

  if (!file) {
    handle_error("Error opening file");
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    handle_error("Error seeking file");
  }

  long file_size = ftell(file);

  if (file_size < 0 || (size_t)file_size > buffer_size) {
    handle_error("Invalid file size");
  }

  if (fseek(file, 0, SEEK_SET) != 0) {
    handle_error("Error seeking file");
  }

  if (fread(buffer, 1, file_size, file) != (size_t)file_size) {
    handle_error("Error reading file");
  }

  fclose(file);
  return file_size;
}

void print_file(const char *filename, const char *color) {
  FILE *file = fopen(filename, "r");

  if (!file) {
    handle_error("Error opening file");
  }

  printf("%s", color);

  char line[256];

  while (fgets(line, sizeof(line), file)) {
    printf("%s", line);
  }

  fclose(file);
  printf(CRESET);
}

int verify(const char *message_path, const char *sign_path, EVP_PKEY *pubkey);

int main() {
  const char *message_files[] = {"message1.txt", "message2.txt", "message3.txt"};

  const char *signature_files[] = {"signature1.sig", "signature2.sig", "signature3.sig"};

  // Open public key file
  FILE *key_file = fopen("public_key.pem", "r");

  if (key_file == NULL) {
    handle_error("Error opening public key");
  }

  // Load public key
  EVP_PKEY *pubkey = PEM_read_PUBKEY(key_file, NULL, NULL, NULL);

  fclose(key_file);

  if (pubkey == NULL) {
    ERR_print_errors_fp(stderr);
    return EXIT_FAILURE;
  }

  // Verify each message
  for (int i = 0; i < 3; i++) {
    printf("... Verifying message %d ...\n", i + 1);

    int result = verify(message_files[i], signature_files[i], pubkey);

    if (result < 0) {
      printf("Unknown authenticity of message %d\n", i + 1);
      print_file(message_files[i], CRESET);

    } else if (result == 0) {
      printf("Do not trust message %d!\n", i + 1);
      print_file(message_files[i], RED);

    } else {
      printf("Message %d is authentic!\n", i + 1);
      print_file(message_files[i], GRN);
    }
  }

  // Free public key
  EVP_PKEY_free(pubkey);

  return 0;
}

int verify(const char *message_path, const char *sign_path, EVP_PKEY *pubkey) {

#define MAX_FILE_SIZE 512

  unsigned char message[MAX_FILE_SIZE];
  unsigned char signature[MAX_FILE_SIZE];

  // Read message file
  size_t message_size = read_all_bytes(message_path, message, MAX_FILE_SIZE);

  // Read signature file
  size_t signature_size = read_all_bytes(sign_path, signature, MAX_FILE_SIZE);

  // Create digest context
  EVP_MD_CTX *mdctx = EVP_MD_CTX_new();

  if (mdctx == NULL) {
    ERR_print_errors_fp(stderr);
    return -1;
  }

  // Initialize verification
  if (EVP_DigestVerifyInit(mdctx, NULL, EVP_sha256(), NULL, pubkey) != 1) {
    ERR_print_errors_fp(stderr);
    EVP_MD_CTX_free(mdctx);
    return -1;
  }

  // Process message
  if (EVP_DigestVerifyUpdate(mdctx, message, message_size) != 1) {
    ERR_print_errors_fp(stderr);
    EVP_MD_CTX_free(mdctx);
    return -1;
  }

  // Verify signature
  int result = EVP_DigestVerifyFinal(mdctx, signature, signature_size);

  // Free digest context
  EVP_MD_CTX_free(mdctx);

  return result;
}
