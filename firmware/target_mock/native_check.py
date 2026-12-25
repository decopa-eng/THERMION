"""Run the same unavailable composition natively, never on ESP32."""
import pathlib
import subprocess
import tempfile
import sys
root=pathlib.Path(__file__).resolve().parent
sources=["../host/components/thm_runtime/runtime.cpp","../host/components/thm_sensor/mock_sensor.cpp","../host/components/thm_safety/mock_safety.cpp","../host/components/thm_output_gate/mock_output_gate.cpp","../host/components/thm_modes/mock_modes.cpp","../host/components/thm_regulation/mock_regulation.cpp","../host/components/thm_heater/mock_heater.cpp","../host/components/thm_fan/mock_fan.cpp","../host/components/thm_config/mock_config.cpp","../host/components/thm_config/mock_fault_journal.cpp","../host/components/thm_diagnostics/mock_diagnostics.cpp","../host/components/thm_local_ui/mock_local_ui.cpp","../host/components/thm_app/foundation.cpp","components/thm_board/mock_board.cpp","components/thm_hal/mock_hal.cpp","components/thm_storage/mock_unavailable_storage.cpp","main/unavailable_composition.cpp","native/main.cpp"]
includes=["../host/components/thm_contracts/include","../host/components/thm_platform/include","../host/components/thm_runtime/include","../host/components/thm_sensor/include","../host/components/thm_safety/include","../host/components/thm_output_gate/include","../host/components/thm_modes/include","../host/components/thm_regulation/include","../host/components/thm_heater/include","../host/components/thm_fan/include","../host/components/thm_config/include","../host/components/thm_diagnostics/include","../host/components/thm_local_ui/include","../host/components/thm_app/include","components/thm_board/include","components/thm_hal/include","components/thm_storage/include"]
with tempfile.TemporaryDirectory() as directory:
    executable=pathlib.Path(directory)/"native"
    flags=["-std=gnu++23","-Wall","-Wextra","-Wconversion","-Wsign-conversion","-Werror"]
    if "--sanitize" in sys.argv:
        flags += ["-fsanitize=address,undefined","-fno-omit-frame-pointer"]
    subprocess.run(["g++",*flags,*["-I"+str(root/p) for p in includes],*[str(root/p) for p in sources],"-o",str(executable)],check=True)
    subprocess.run([str(executable)],check=True)
