#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct mbedtls_sha256_context{uint8_t x[32];size_t n;};
inline void mbedtls_sha256_init(mbedtls_sha256_context* c){memset(c,0,sizeof(*c));}
inline void mbedtls_sha256_free(mbedtls_sha256_context*){}
inline int mbedtls_sha256_starts(mbedtls_sha256_context* c,int){mbedtls_sha256_init(c);return 0;}
inline int mbedtls_sha256_update(mbedtls_sha256_context* c,const unsigned char* p,size_t n){for(size_t i=0;i<n;++i)c->x[(c->n++)%32]^=p[i];return 0;}
inline int mbedtls_sha256_finish(mbedtls_sha256_context* c,unsigned char* h){memcpy(h,c->x,32);return 0;}
inline int mbedtls_sha256(const unsigned char* p,size_t n,unsigned char* h,int){mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_update(&c,p,n);return mbedtls_sha256_finish(&c,h);}
