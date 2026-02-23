# GetAdaptersAddresses for C++
[公式ドキュメント](https://learn.microsoft.com/ja-jp/windows/win32/api/iphlpapi/nf-iphlpapi-getadaptersaddresses "Learn Microsoft")
より記載のあるGetAdaptersAddressesをC++用に変更しました．MSVC独自の書式指定子や型の使用をやめ，MinGW(g++)でビルド可能にしました．  
また，公式のサンプルコードでは日本語対応(`wchar_t*`への対応)ができていなかったため，正しく表示されるように変更しました．

基本的な動作は公式サンプルと同じです．コンパイル時に`ws2_32.lib` `iphlpapi.lib`をリンクすることを忘れずに

CMakeでのコンパイル
```sh
mkdir build
cd build 
cmake ..
cmake --build . --config Release
```
実行ファイルは`build/Release`に配置されます