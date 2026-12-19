#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "Game/AIData.hpp"
#include "Game/Game.hpp"

namespace py = pybind11;

PYBIND11_MODULE(SpaceShooter_IA, m)
{
    m.doc() = "Environnement SpaceShooter 2D C++ pour TensorFlow";

    py::class_<AIDataInput>(m, "AIDataInput")
        .def(py::init<>())
        .def_readwrite("obs", &AIDataInput::obs)
        .def_readwrite("shoot_reward", &AIDataInput::shoot_reward)
        .def_readwrite("move_reward", &AIDataInput::move_reward)
        .def_readwrite("done", &AIDataInput::done)
        .def_readwrite("score", &AIDataInput::score)
        .def_readwrite("ticks", &AIDataInput::ticks);

    py::class_<AIDataOutput>(m, "AIDataOutput")
        .def(py::init<>())
        .def_readwrite("up", &AIDataOutput::up)
        .def_readwrite("down", &AIDataOutput::down)
        .def_readwrite("left", &AIDataOutput::left)
        .def_readwrite("right", &AIDataOutput::right)
        .def_readwrite("shoot", &AIDataOutput::shoot)
        .def_readwrite("x", &AIDataOutput::x)
        .def_readwrite("y", &AIDataOutput::y);

    py::class_<Game>(m, "Game")
        .def(py::init<>())
        .def("reset", &Game::Reset)
        .def("step", &Game::Step, py::arg("ai_output"))
        .def("showaiplay", &Game::ShowAIPlay, py::arg("show"));
}
