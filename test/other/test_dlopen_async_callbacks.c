#include <assert.h>
#include <dlfcn.h>
#include <emscripten/emscripten.h>
#include <emscripten/promise.h>
#include <stdbool.h>
#include <stdio.h>

bool returned = true;

void onsuccess(void* name, void* handle) {
  assert(returned && handle);
  printf("loaded %s\n", (char*)name);
}

void onerror(void* name) {
  assert(returned);
  printf("failed %s\n", (char*)name);
}

em_promise_result_t onfulfilled(void** result, void* name, void* handle) {
  onsuccess(name, handle);
  return EM_PROMISE_FULFILL;
}

em_promise_result_t onrejected(void** result, void* name, void* reason) {
  onerror(name);
  return EM_PROMISE_FULFILL;
}

void open_promise(const char* file, int flags, char* name) {
  em_promise_t p = emscripten_dlopen_promise(file, flags);
  emscripten_promise_destroy(
    emscripten_promise_then(p, onfulfilled, onrejected, name));
  emscripten_promise_destroy(p);
}

void open_promises(void* arg) {
  open_promise(CASE_FILE, CASE_FLAGS, "promise");
}

// None of these has anything to load, so each result is known right away.
void side_loaded(void* arg, void* handle) {
  returned = false;
  emscripten_dlopen(CASE_FILE, CASE_FLAGS, "callback", onsuccess, onerror);
  returned = true;
  emscripten_async_call(open_promises, NULL, 50);
}

int main(void) {
  emscripten_dlopen("libside.so", RTLD_NOW, NULL, side_loaded, onerror);
  return 0;
}
