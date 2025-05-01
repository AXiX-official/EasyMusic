#include <iostream>

#include "../src/util/String.hpp"

struct SearchResultPage_struct {
  std::wstring keyword;
  int PlayALL = 0;
  int DownloadALL = 0;
  size_t itemNum = 0;
};

SearchResultPage_struct SearchResultPage = {};

void test(const String& keyword) {
  SearchResultPage.keyword = keyword;
  std::wcout << keyword << std::endl;
}

int main() {
  // 使用 std::string 初始化 String 对象
  std::wstring original_str = L"Hello, world!";
  test(original_str);
  return 0;
}