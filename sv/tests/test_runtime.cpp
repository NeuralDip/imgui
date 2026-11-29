#ifdef _MSC_VER
#include <cstdlib>
#include <crtdbg.h>
namespace
{
struct TestRuntime
{
    TestRuntime()
    {
        _set_error_mode(_OUT_TO_STDERR);
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    }
} test_runtime;
}
#endif
