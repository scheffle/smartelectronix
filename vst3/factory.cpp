/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

#include "../Bouncy/BouncyCommon.h"
#include "../Cyanide2/CyanideCommon.h"
#include "../CrazyIvan/CrazyIvanCommon.h"
#include "../H2O/H2OCommon.h"
#include "../Madshifta/MadshiftaCommon.h"
#include "../Smexoscope/SmexoscopeCommon.h"
#include "../SupaPhaser/SupaPhaserCommon.h"
#include "../SupaTrigga/SupaTriggerCommon.h"

#include "public.sdk/source/main/pluginfactory_constexpr.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
BEGIN_FACTORY_DEF ("Smartelectronix", "http://", "email:", 16)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::SupaPhaserProcessorUID, PClassInfo::kManyInstances,
		   kVstAudioEffectClass, "SupaPhaser", Vst::kDistributable, Vst::PlugType::kFxModulation,
		   "1.0.0", kVstVersionString, SmartElectronix::createSupaPhaserProcessor, nullptr)

DEF_CLASS (SmartElectronix::SupaPhaserControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "SupaPhaser", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createSupaPhaserController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::SupaTriggerProcessorUID, PClassInfo::kManyInstances,
		   kVstAudioEffectClass, "SupaTrigga", Vst::kDistributable, Vst::PlugType::kFxTools,
		   "1.0.0", kVstVersionString, SmartElectronix::createSupaTriggerProcessor, nullptr)

DEF_CLASS (SmartElectronix::SupaTriggerControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "SupaTrigga", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createSupaTriggerController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::MadshiftaProcessorUID, PClassInfo::kManyInstances, kVstAudioEffectClass,
		   "Madshifta", Vst::kDistributable, Vst::PlugType::kFxPitchShift, "1.0.0",
		   kVstVersionString, SmartElectronix::createMadshiftaProcessor, nullptr)

DEF_CLASS (SmartElectronix::MadshiftaControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "Madshifta", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createMadshiftaController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::H2OProcessorUID, PClassInfo::kManyInstances, kVstAudioEffectClass,
		   "H2O", Vst::kDistributable, Vst::PlugType::kFxDynamics, "1.0.0", kVstVersionString,
		   SmartElectronix::createH2OProcessor, nullptr)

DEF_CLASS (SmartElectronix::H2OControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "H2O", Vst::kDistributable, "", "1.0.0", kVstVersionString,
		   SmartElectronix::createH2OController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::CyanideProcessorUID, PClassInfo::kManyInstances, kVstAudioEffectClass,
		   "Cyanide2", Vst::kDistributable, Vst::PlugType::kFxDistortion, "1.0.0",
		   kVstVersionString, SmartElectronix::createCyanideProcessor, nullptr)

DEF_CLASS (SmartElectronix::CyanideControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "Cyanide2", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createCyanideController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::CrazyIvanProcessorUID, PClassInfo::kManyInstances, kVstAudioEffectClass,
		   "CrazyIvan", Vst::kDistributable, Vst::PlugType::kFx, "1.0.0", kVstVersionString,
		   SmartElectronix::createCrazyIvanProcessor, nullptr)

DEF_CLASS (SmartElectronix::CrazyIvanControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "CrazyIvan", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createCrazyIvanController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::BouncyProcessorUID, PClassInfo::kManyInstances,
		   kVstAudioEffectClass, "Bouncy", Vst::kDistributable, Vst::PlugType::kFxDelay,
		   "1.0.0", kVstVersionString, SmartElectronix::createBouncyProcessor, nullptr)

DEF_CLASS (SmartElectronix::BouncyControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "Bouncy", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createBouncyController, nullptr)

//------------------------------------------------------------------------
DEF_CLASS (SmartElectronix::SmexoscopeProcessorUID, PClassInfo::kManyInstances,
		   kVstAudioEffectClass, "s(M)exoscope", Vst::kDistributable, Vst::PlugType::kFxAnalyzer,
		   "1.0.0", kVstVersionString, SmartElectronix::createSmexoscopeProcessor, nullptr)

DEF_CLASS (SmartElectronix::SmexoscopeControllerUID, PClassInfo::kManyInstances,
		   kVstComponentControllerClass, "s(M)exoscope", Vst::kDistributable, "", "1.0.0",
		   kVstVersionString, SmartElectronix::createSmexoscopeController, nullptr)

//------------------------------------------------------------------------
END_FACTORY
