#include "../src/simulator/airport_simulator.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    AirportSimulator sim;
    AirportGateState gate;
    AirportFlightState flight;

    assert(airport_simulator_init(&sim) == 0);
    assert(airport_simulator_load_demo_scenario(&sim) == 0);
    assert(airport_simulator_emit(&sim, EVENT_FLIGHT_DELAYED,
                                  "TU701", NULL, 25, 1800000100) == 0);
    assert(airport_simulator_emit(&sim, EVENT_GATE_UNAVAILABLE,
                                  NULL, "G12", 0, 1800000200) == 0);
    assert(airport_state_get_gate(&sim.state, "G12", &gate) == AIRPORT_STATE_OK);
    assert(gate.gate.status == AIRPORT_GATE_UNAVAILABLE);
    assert(airport_state_get_flight(&sim.state, "TU701", &flight) == AIRPORT_STATE_OK);
    assert(flight.estimated_arrival == flight.flight.scheduled_arrival + 25 * 60);
    puts("core integration: all tests passed");
    return 0;
}
