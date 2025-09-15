#include "debug_detector.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
#elif defined(__APPLE__)
  #include <sys/types.h>
  #include <sys/sysctl.h>
  #include <unistd.h>
#else // linux / android
  #include <fstream>
  #include <string>
  #include <unistd.h>
#endif

using namespace godot;

DebugDetector::DebugDetector() {}
DebugDetector::~DebugDetector() {}

void DebugDetector::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_debugger_attached"), &DebugDetector::is_debugger_attached);
    ClassDB::bind_method(D_METHOD("get_tracer_pid"), &DebugDetector::get_tracer_pid);
}

#ifdef _WIN32
bool DebugDetector::is_debugger_attached() {
    if (IsDebuggerPresent()) return true;
    BOOL remote = FALSE;
    if (CheckRemoteDebuggerPresent(GetCurrentProcess(), &remote) && remote) return true;
    return false;
}
int DebugDetector::get_tracer_pid() { return -1; }

#elif defined(__APPLE__)
bool DebugDetector::is_debugger_attached() {
    int mib[4];
    struct kinfo_proc info;
    size_t size = sizeof(info);

    mib[0] = CTL_KERN;
    mib[1] = KERN_PROC;
    mib[2] = KERN_PROC_PID;
    mib[3] = getpid();

    if (sysctl(mib, 4, &info, &size, NULL, 0) == -1) return false;
    return (info.kp_proc.p_flag & P_TRACED) != 0;
}
int DebugDetector::get_tracer_pid() { return -1; }

#else // Linux/Android
bool DebugDetector::is_debugger_attached() {
    std::ifstream status_file("/proc/self/status");
    if (!status_file.is_open()) return false;

    std::string line;
    while (std::getline(status_file, line)) {
        if (line.rfind("TracerPid:", 0) == 0) {
            std::size_t pos = line.find_first_of("0123456789");
            if (pos != std::string::npos) {
                int tracer = std::stoi(line.substr(pos));
                return tracer != 0;
            }
        }
    }
    return false;
}
int DebugDetector::get_tracer_pid() {
    std::ifstream status_file("/proc/self/status");
    if (!status_file.is_open()) return -1;

    std::string line;
    while (std::getline(status_file, line)) {
        if (line.rfind("TracerPid:", 0) == 0) {
            std::size_t pos = line.find_first_of("0123456789");
            if (pos != std::string::npos) {
                return std::stoi(line.substr(pos));
            }
        }
    }
    return -1;
}
#endif

// Register class
extern "C" {

// Godot will call this when loading the extension
GDExtensionBool GDE_EXPORT debug_detector_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization
) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    // Initializer callback must take ModuleInitializationLevel
    init_obj.register_initializer([](godot::ModuleInitializationLevel p_level) {
        if (p_level == godot::MODULE_INITIALIZATION_LEVEL_CORE) {
            godot::ClassDB::register_class<DebugDetector>();
        }
    });

    // Optional terminator
    init_obj.register_terminator([](godot::ModuleInitializationLevel p_level) {
        // cleanup if needed
    });

    init_obj.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_CORE);

    return init_obj.init();
}

} // extern "C"
