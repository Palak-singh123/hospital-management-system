#pragma once
#include <array>
#include <string>
#include <stdexcept>
#include <random>
#ifdef __APPLE__
#include <CommonCrypto/CommonKeyDerivation.h>
#include <Security/Security.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
inline std::string hex(const unsigned char* p,size_t n){const char* d="0123456789abcdef";std::string s;for(size_t i=0;i<n;++i){s+=d[p[i]>>4];s+=d[p[i]&15];}return s;}
inline std::string salt(){std::array<unsigned char,16> b{};
#ifdef __APPLE__
if(SecRandomCopyBytes(kSecRandomDefault,b.size(),b.data())!=errSecSuccess)throw std::runtime_error("Random generator failed");
#else
if(RAND_bytes(b.data(),static_cast<int>(b.size()))!=1)throw std::runtime_error("Random generator failed");
#endif
return hex(b.data(),b.size());}
inline std::string hashPassword(const std::string& password,const std::string& s){std::array<unsigned char,32> b{};
#ifdef __APPLE__
if(CCKeyDerivationPBKDF(kCCPBKDF2,password.data(),password.size(),reinterpret_cast<const unsigned char*>(s.data()),s.size(),kCCPRFHmacAlgSHA256,600000,b.data(),b.size())!=0)throw std::runtime_error("Password hashing failed");
#else
if(PKCS5_PBKDF2_HMAC(password.data(),static_cast<int>(password.size()),reinterpret_cast<const unsigned char*>(s.data()),static_cast<int>(s.size()),600000,EVP_sha256(),static_cast<int>(b.size()),b.data())!=1)throw std::runtime_error("Password hashing failed");
#endif
return hex(b.data(),b.size());}
inline bool equalHash(const std::string& a,const std::string& b){if(a.size()!=b.size())return false;unsigned char diff=0;for(size_t i=0;i<a.size();++i)diff|=static_cast<unsigned char>(a[i]^b[i]);return diff==0;}
