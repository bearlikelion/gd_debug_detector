#ifndef DEBUG_DETECTOR_H
#define DEBUG_DETECTOR_H

#include <godot_cpp/classes/object.hpp>
using namespace godot;

class DebugDetector : public Object {
    GDCLASS(DebugDetector, Object);

protected:
    static void _bind_methods();

public:
    DebugDetector();
    ~DebugDetector();

    bool is_debugger_attached();
    int get_tracer_pid();
};

#endif // DEBUG_DETECTOR_H
