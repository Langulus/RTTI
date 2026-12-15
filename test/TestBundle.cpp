#include <Langulus/Logger.hpp>
#include <Langulus/RTTI/Registry.hpp>

int main() {
   (void) Langulus::Logger::GlobalState.GetCurrentIntent();
   return Langulus::RTTI::Registry::GetAmbiguousMeta("unregistered").empty() ? 0 : 1;
}
