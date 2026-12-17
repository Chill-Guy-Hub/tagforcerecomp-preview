#ifdef _WIN32
extern "C" __declspec(dllexport) int tf_test_value() { return 42; }
#else
extern "C" int tf_test_value() { return 42; }
#endif
