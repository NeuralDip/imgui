#pragma once
#include <string>
#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
#include <string_view>
#endif

// Single source of tooltip wording for core ImGui, demos, SV and registered controls.
// Printf templates are constants; runtime values remain separate arguments.
// The typed SV helpers substitute values as data, not format strings or markdown.
namespace SvImGui { namespace Tooltips
{
static const char Previous[] = "Previous";
static const char Next[] = "Next";
static const char Today[] = "Today";
static const char Minimize[] = "Minimize";
static const char Restore[] = "Restore";
static const char Maximize[] = "Maximize";
static const char Close[] = "Close";
static const char ObjectFormat[] = "{label}\n{details}";
static const char QuarterFormat[] = "{project}: {first_line}";
static const char DemoCalendarDetails[] = "Application-owned plain-text details.";
static const char DemoCreatedCalendarDetails[] = "Created by the application's callback.";
namespace RichMarkdown
{
static const char WrapLines[] = "Wrap the long lines";
static const char UnwrapLines[] = "Unwrap the long lines";
static const char Copied[] = "Copied!";
static const char Copy[] = "Copy";
static const char UntitledSection[] = "(top)";
}
// Core and demo printf templates keep runtime values in argument positions.
namespace Core
{
static const char DragColorPreview[] = "Color";
static const char ErrorInWindowFormat[] = "In window '%s': %s";
static const char MissingWindowName[] = "NULL";
static const char MoreErrors[] = "(and more errors)";
static const char ConflictingIdFormat[] = "Programmer error: %d visible items with conflicting ID!";
static const char ConflictingIdAdvice[] = "Code should use PushID()/PopID() in loops, or append \"##xx\" to same-label identifiers!";
static const char EmptyLabelAdvice[] = "Empty label e.g. Button(\"\") == same ID as parent widget/node. Use Button(\"##xx\") instead!";
static const char ConflictingIdDisableAdvice[] = "Set io.ConfigDebugHighlightIdConflicts=false to disable this warning in non-programmers builds.";
static const char ErrorHintUsePicker[] = "(Hold Ctrl to: use ";
static const char ErrorItemPicker[] = "Item Picker";
static const char ErrorHintBreak[] = " to break in item call-stack, or ";
static const char ErrorIdStackFaq[] = "read FAQ \"About ID Stack System\"";
static const char ErrorIdStackFaqUrl[] = "https://github.com/ocornut/imgui/blob/master/docs/FAQ.md#qa-usage";
static const char ErrorHintHoldCtrl[] = "(Hold Ctrl to: ";
static const char ErrorEnableAsserts[] = "Enable Asserts";
static const char ErrorHintClose[] = ")";
static const char ErrorTitle[] = "MESSAGE FROM DEAR IMGUI";
static const char Open[] = "Open '%s'";
static const char HoldSHIFTToEnableDockingWindow[] = "Hold SHIFT to enable Docking window.";
static const char ClickAndDragToMoveOrUndockWholeNode[] = "Click and drag to move or undock whole node.";
static const char TextFormat[] = "%s";
static const char PendingDragPreview[] = "...";
static const char ThisIsScalingFontOnlyGeneralScalingWillCome[] = "- This is scaling font only. General scaling will come later.";
static const char RequiresDefineIMGUIENABLESTBTRUETYPE[] = "Requires #define IMGUI_ENABLE_STB_TRUETYPE";
static const char RequiresDefineIMGUIENABLEFREETYPEImguiFreetypeCpp[] = "Requires #define IMGUI_ENABLE_FREETYPE + imgui_freetype.cpp.";
static const char DestroyCacheAndCustomRectangles[] = "Destroy cache and custom rectangles.";
static const char WillCallTheIMDEBUGBREAKMacroToBreak[] = "Will call the IM_DEBUG_BREAK() macro to break in debugger.\nWarning: If you don't have a debugger attached, this will probably crash.";
static const char YouCanAlsoCallImGuiShowDebugLogWindowFromYourCode[] = "You can also call ImGui::ShowDebugLogWindow() from your code.";
static const char YouCanAlsoCallImGuiShowIDStackToolWindowFromYourCode[] = "You can also call ImGui::ShowIDStackToolWindow() from your code.";
static const char SomeCallsToBeginBeginChildWillReturnFalseWill[] = "Some calls to Begin()/BeginChild() will return false.\n\nWill cycle through window depths then repeat. Windows should be flickering while running.";
static const char YouCanAlsoCallImGuiDebugTextEncodingFromYourCode[] = "You can also call ImGui::DebugTextEncoding() from your code with a given string to test that your UTF-8 encoding settings are correct.";
static const char DearImGuiUsesMonitorDataToQueryDPISettings[] = "Dear ImGui uses monitor data:\n- to query DPI settings on a per monitor basis\n- to position popup/tooltips so they don't straddle monitors.";
static const char DeclaredShortcutRoutesAutomaticallySetKeyOwnerWhenMods[] = "Declared shortcut routes automatically set key owner when mods matches.";
static const char InSetShortcutRoutingForThisKeyChord[] = "in SetShortcutRouting() for this KeyChord";
static const char InWindow[] = "In window \"%s\"";
static const char ToCallIMDEBUGBREAK[] = "To call IM_DEBUG_BREAK() %s:";
static const char PressPauseBreakOnKeyboard[] = "- Press 'Pause/Break' on keyboard.";
static const char PressPauseBreakOnKeyboardOrClickMayAlter[] = "- Press 'Pause/Break' on keyboard.\n- or Click (may alter focus/active id).\n- or navigate using keyboard and press space.";
static const char ChooseOneWayThatDoesnTInterfereWithWhat[] = "Choose one way that doesn't interfere with what you are trying to debug!\nYou need a debugger attached or this will crash!";
static const char CodepointU[] = "Codepoint: U+%04X";
static const char Visible[] = "Visible: %d";
static const char AdvanceX[] = "AdvanceX: %.1f";
static const char Pos[] = "Pos: (%.2f,%.2f)->(%.2f,%.2f)";
static const char UV[] = "UV: (%.3f,%.3f)->(%.3f,%.3f)";
static const char PackId0xXRectAt[] = "PackId: 0x%X (%dx%d rect at %d,%d)";
static const char SourceIdx[] = "SourceIdx: %d";
static const char InBegin[] = "in Begin()";
static const char PastErrorsSkipped[] = "%d past errors skipped.";
static const char HoldShiftWhenClickingToEnableFor2Frames[] = "Hold Shift when clicking to enable for 2 frames only (useful for spammy log entries)";
static const char ExceptInputRoutingWhichIsSpammy[] = "(except InputRouting which is spammy)";
static const char InItemAdd[] = "in ItemAdd()";
static const char HoveredId0x[] = "HoveredId: 0x%08X";
static const char PressESCToAbortPicking[] = "Press ESC to abort picking.";
static const char Left[] = "Left";
static const char Right[] = "Right";
static const char Middle[] = "Middle";
static const char RemapWCtrlShiftClickAnywhereToSelectNew[] = "Remap w/ Ctrl+Shift: click anywhere to select new mouse button.";
static const char ClickButtonToBreakInDebuggerRemapWCtrl[] = "Click %s Button to break in debugger! (remap w/ Ctrl+Shift)";
static const char HoverAnItemWithTheMouseToDisplayElements[] = "Hover an item with the mouse to display elements of the ID Stack leading to the item's final ID.\nEach level of the stack correspond to a PushID() call.\nAll levels of the stack are hashed together to make the final ID of a widget (ID displayed at the bottom level of the stack).\nRead FAQ entry about the ID stack for details.";
static const char LoadAdditionalFontsWithIoFontsAddFontXXXFunctionsRead[] =
    "- Load additional fonts with io.Fonts->AddFontXXX() functions.\n"
    "- Read FAQ and docs/FONTS.md for more details.";
static const char LoadAdditionalFontsWithIoFontsAddFontXXXFunctionsThe[] =
    "- Load additional fonts with io.Fonts->AddFontXXX() functions.\n"
    "- The font atlas is built when calling io.Fonts->GetTexDataAsXXXX() or io.Fonts->Build().\n"
    "- Read FAQ and docs/FONTS.md for more details.\n"
    "- Legacy backend: if you need to add/remove fonts at runtime (e.g. for DPI change), do it before calling NewFrame().";
static const char TextRangeFormat[] = "%.*s";
static const char RGB[] = "#%02X%02X%02X\nR: %d, G: %d, B: %d\n(%.3f, %.3f, %.3f)";
static const char RGBA[] = "#%02X%02X%02X%02X\nR:%d, G:%d, B:%d, A:%d\n(%.3f, %.3f, %.3f, %.3f)";
static const char HSV[] = "H: %.3f, S: %.3f, V: %.3f";
static const char HSVA[] = "H: %.3f, S: %.3f, V: %.3f, A: %.3f";
static const char PlotLinesFormat[] = "%d: %8.4g\n%d: %8.4g";
static const char PlotHistogramFormat[] = "%d: %8.4g";
static const char InBeginTable[] = "in BeginTable()";
}
namespace Demo
{
static const char EnableKeyboardControls[] = "Enable keyboard controls.";
static const char EnableGamepadControlsRequireBackendToSetIoBackendFlags[] = "Enable gamepad controls. Require backend to set io.BackendFlags |= ImGuiBackendFlags_HasGamepad.\n\nRead instructions in imgui.cpp for details.";
static const char InstructDearImguiToDisableMouseInputsAndInteractions[] = "Instruct dear imgui to disable mouse inputs and interactions.";
static const char InstructBackendToNotAlterMouseCursorShapeAnd[] = "Instruct backend to not alter mouse cursor shape and visibility.";
static const char InstructDearImguiToDisableKeyboardInputsAndInteractions[] = "Instruct dear imgui to disable keyboard inputs and interactions.";
static const char EnableInputQueueTricklingSomeTypesOfEventsSubmitted[] = "Enable input queue trickling: some types of events submitted during the same frame (e.g. button down + up) will be spread over multiple frames, improving interactions with low framerates.";
static const char InstructDearImGuiToRenderAMouseCursorItself[] = "Instruct Dear ImGui to render a mouse cursor itself. Note that a mouse cursor rendered via your application GPU rendering path will feel more laggy than hardware cursor, but will be more in sync with your other visuals.\n\nSome desktop applications may use both kinds of cursors (e.g. enable software cursor only when resizing/dragging something).";
static const char DirectionalTabbingNavigationTeleportsTheMouseCursorMayBe[] = "Directional/tabbing navigation teleports the mouse cursor. May be useful on TV/console systems where moving a virtual mouse is difficult";
static const char PressingEscapeClearsFocusedItem[] = "Pressing Escape clears focused item.";
static const char PressingEscapeClearsFocusedWindow[] = "Pressing Escape clears focused window.";
static const char UsingDirectionalNavigationKeyMakesTheCursorVisibleMouse[] = "Using directional navigation key makes the cursor visible. Mouse click hides the cursor.";
static const char NavigationCursorIsAlwaysVisible[] = "Navigation cursor is always visible.";
static const char DragFromWindowTitleBarOrTheirTabTo[] = "Drag from window title bar or their tab to dock/undock. Hold SHIFT to enable docking.\n\nDrag from window menu button (upper-left button) to undock an entire node (all windows).";
static const char DragFromWindowTitleBarOrTheirTabTo2[] = "Drag from window title bar or their tab to dock/undock. Hold SHIFT to disable docking.\n\nDrag from window menu button (upper-left button) to undock an entire node (all windows).";
static const char SimplifiedDockingModeDisableWindowSplittingSoDockingIs[] = "Simplified docking mode: disable window splitting, so docking is limited to merging multiple windows together into tab-bars.";
static const char SimplifiedDockingModeDisableWindowMergingIntoASame[] = "Simplified docking mode: disable window merging into a same tab-bar, so docking is limited to splitting windows.";
static const char EnableDockingWhenHoldingShiftOnlyAllowToDrop[] = "Enable docking when holding Shift only (allow to drop in wider space, reduce visual noise)";
static const char CreateADockingNodeAndTabBarOnSingle[] = "Create a docking node and tab-bar on single floating windows.";
static const char MakeWindowOrViewportTransparentWhenDockingAndOnly[] = "Make window or viewport transparent when docking and only display docking boxes on the target viewport. Useful if rendering of multiple viewport cannot be synced. Best used with ConfigViewportsNoAutoMerge.";
static const char BetaEnableBetaMultiViewportsSupportSeeImGuiPlatformIOFor[] = "[beta] Enable beta multi-viewports support. See ImGuiPlatformIO for details.";
static const char SetToMakeAllFloatingImguiWindowsAlwaysCreate[] = "Set to make all floating imgui windows always create their own viewport. Otherwise, they are merged into the main host viewports when overlapping it.";
static const char NoteSomePlatformBackendsMayNotReflectAChange[] = "(note: some platform backends may not reflect a change of this value for existing viewports, and may need the viewport to be recreated)";
static const char WhenAPlatformWindowIsFocusedEGUsing[] = "When a platform window is focused (e.g. using Alt+Tab, clicking Platform Title Bar), apply corresponding focus on imgui windows (may clear focus/active id from imgui windows location in other platform windows). In principle this is better enabled but we provide an opt-out, because some Linux window managers tend to eagerly focus windows (e.g. on mouse hover, or even a simple window pos/size change).";
static const char EnableResizingOfWindowsFromTheirEdgesAndFrom[] = "Enable resizing of windows from their edges and from the lower-left corner.\nThis requires ImGuiBackendFlags_HasMouseCursors for better mouse cursor feedback.";
static const char EXPERIMENTALCtrlCCopyTheContentsOfFocusedWindow[] = "*EXPERIMENTAL* Ctrl+C copy the contents of focused window into the clipboard.\n\nExperimental because:\n- (1) has known issues with nested Begin/End pairs.\n- (2) text output quality varies.\n- (3) text output is in submission order rather than spatial order.";
static const char EnableScrollingPageByPageWhenClickingOutsideThe[] = "Enable scrolling page by page when clicking outside the scrollbar grab.\nWhen disabled, always scroll to clicked location.\nWhen enabled, Shift+Click scrolls to clicked location.";
static const char EnableBlinkingCursorOptionalAsSomeUsersConsiderIt[] = "Enable blinking cursor (optional as some users consider it to be distracting).";
static const char PressingEnterWillReactivateItemAndSelectAllText[] = "Pressing Enter will reactivate item and select all text (single-line only).";
static const char EnableTurningDragXXXWidgetsIntoTextInputWithA[] = "Enable turning DragXXX widgets into text input with a simple mouse click-release (without moving).";
static const char SwapCmdCtrlKeysEnableVariousMacOSStyleBehaviors[] = "Swap Cmd<>Ctrl keys, enable various MacOS style behaviors.";
static const char OptionsToConfigureHowWeHandleRecoverableErrorsError[] =
    "Options to configure how we handle recoverable errors.\n"
    "- Error recovery is not perfect nor guaranteed! It is a feature to ease development.\n"
    "- You not are not supposed to rely on it in the course of a normal application run.\n"
    "- Possible usage: facilitate recovery from errors triggered from a scripting language or after specific exceptions handlers.\n"
    "- Always ensure that on programmers seat you have at minimum Asserts or Tooltips enabled when making direct imgui API call! "
    "Otherwise it would severely hinder your ability to catch and correct mistakes!";
static const char EnableVariousToolsCallingIMDEBUGBREAKRequiresA[] = "Enable various tools calling IM_DEBUG_BREAK().\n\nRequires a debugger being attached, otherwise IM_DEBUG_BREAK() options will appear to crash your application.";
static const char HighlightAndShowAnErrorMessageWhenMultipleItems[] = "Highlight and show an error message when multiple items have conflicting identifiers.";
static const char FirstCallsToBeginBeginChildWillReturnFalseTHIS[] = "First calls to Begin()/BeginChild() will return false.\n\nTHIS OPTION IS DISABLED because it needs to be set at application boot-time to make sense. Showing the disabled option is a way to make this feature easier to discover.";
static const char SomeCallsToBeginBeginChildWillReturnFalseWill[] = "Some calls to Begin()/BeginChild() will return false.\n\nWill cycle through window depths then repeat. Windows should be flickering while running.";
static const char OptionToDeactivateIoAddFocusEventFalseHandlingMayFacilitate[] = "Option to deactivate io.AddFocusEvent(false) handling. May facilitate interactions with a debugger when focus loss leads to clearing inputs data.";
static const char OptionToDefaultAllImDrawListToImDrawFlagsStrokeLegacyMode[] = "Option to default all ImDrawList to ImDrawFlags_StrokeLegacy mode, mimicking pre-1.93.0 rendering.";
static const char OptionToSaveIniDataWithExtraCommentsParticularly[] = "Option to save .ini data with extra comments (particularly helpful for Docking, but makes saving slower).";
static const char ThoseFlagsAreSetByTheBackendsImguiImpl[] =
    "Those flags are set by the backends (imgui_impl_xxx files) to specify their capabilities.\n"
    "Here we expose them as read-only fields to avoid breaking interactions with your backend.";
static const char TheSameContentsCanBeAccessedInToolsStyle[] = "The same contents can be accessed in 'Tools->Style Editor' or by calling the ShowStyleEditor() function.";
static const char TheLoggingAPIRedirectsAllTextOutputSoYou[] =
    "The logging API redirects all text output so you can easily capture the content of "
    "a window or a block. Tree nodes can be automatically expanded.\n"
    "Try opening any of the contents below in this window and then click one of the \"Log To\" button.";
static const char YouCanAlsoCallImGuiLogTextToOutputDirectly[] = "You can also call ImGui::LogText() to output directly to the log without a visual output.";
static const char RequiresIoConfigDebugIsDebuggerPresentTrueToBeSetWeOtherwise[] = "Requires io.ConfigDebugIsDebuggerPresent=true to be set.\n\nWe otherwise disable some extra features to avoid casual users crashing the application.";
static const char IAmATooltip[] = "I am a tooltip";
static const char USERHoldShiftOrUseMouseToSelectText[] =
    "USER:\n"
    "Hold Shift or use mouse to select text.\n"
    "Ctrl+Left/Right to word jump.\n"
    "Ctrl+A or Double-Click to select all.\n"
    "Ctrl+X,Ctrl+C,Ctrl+V for clipboard.\n"
    "Ctrl+Z to undo, Ctrl+Y/Ctrl+Shift+Z to redo.\n"
    "Escape to revert.\n\n"
    "PROGRAMMER:\n"
    "You can use the ImGuiInputTextFlags_CallbackResize facility if you need to wire InputText() "
    "to a dynamic string type. See misc/cpp/imgui_stdlib.h for an example (this is not demonstrated "
    "in imgui_demo.cpp).";
static const char YouCanInputValueUsingTheScientificNotationE[] =
    "You can input value using the scientific notation,\n"
    "  e.g. \"1e+8\" becomes \"100000000\".";
static const char ClickAndDragToEditValueHoldShiftAlt[] =
    "Click and drag to edit value.\n"
    "Hold Shift/Alt for faster/slower edit.\n"
    "Double-Click or Ctrl+Click to input value.";
static const char CtrlClickToInputValue[] = "Ctrl+Click to input value.";
static const char UsingTheFormatStringParameterToDisplayAName[] = "Using the format string parameter to display a name instead of the underlying integer.";
static const char ClickOnTheColorSquareToOpenAColor[] =
    "Click on the color square to open a color picker.\n"
    "Click and hold to use drag and drop.\n"
    "Right-Click on the color square to show options.\n"
    "Ctrl+Click on individual component to input value.\n";
static const char UsingTheSimplifiedOneLinerComboAPIHereRefer[] =
    "Using the simplified one-liner Combo API here.\n"
    "Refer to the \"Combo\" section below for an explanation of how to use the more flexible and general BeginCombo/EndCombo API.";
static const char UsingTheSimplifiedOneLinerListBoxAPIHereRefer[] =
    "Using the simplified one-liner ListBox API here.\n"
    "Refer to the \"List boxes\" section below for an explanation of how to use the more flexible and general BeginListBox/EndListBox API.";
static const char RightClickOnTheIndividualColorWidgetToShow[] = "Right-click on the individual color widget to show options.";
static const char CurrentlyAllThisDoesIsToLiftThe0[] = "Currently all this does is to lift the 0..1 limits on dragging widgets.";
static const char ClickOnTheColorSquareToOpenAColor2[] =
    "Click on the color square to open a color picker.\n"
    "Ctrl+Click on individual component to input value.\n";
static const char WithTheImGuiColorEditFlagsNoInputsFlagYouCanHideAll[] =
    "With the ImGuiColorEditFlags_NoInputs flag you can hide all the slider/text inputs.\n"
    "With the ImGuiColorEditFlags_NoLabel flag you can pass a non-empty label which will only "
    "be used for the tooltip and picker popup.";
static const char WhenNotSpecifiedExplicitlyUserCanRightClickThe[] = "When not specified explicitly, user can right-click the picker to change mode.";
static const char ColorEditDefaultsToDisplayingRGBInputsIfYouDon[] =
    "ColorEdit defaults to displaying RGB inputs if you don't specify a display mode, "
    "but the user can change it with a right-click on those inputs.\n\nColorPicker defaults to displaying RGB+HSV+Hex "
    "if you don't specify a display mode.\n\nYou can change the defaults using io.ConfigColorEditFlags.";
static const char IoConfigColorEditFlagsIsDesignedToAllowYouToSet[] =
    "io.ConfigColorEditFlags is designed to allow you to set boot-time default.\n"
    "We don't have Push/Pop functions because you can force options on a per-widget basis if needed, "
    "and the user can change non-forced ones with the options menu.\nWe don't have a getter to avoid "
    "encouraging you to persistently save values that aren't forward-compatible.";
static const char ByDefaultColorsAreGivenToColorEditAndColorPicker[] =
    "By default, colors are given to ColorEdit and ColorPicker in RGB, but ImGuiColorEditFlags_InputHSV "
    "allows you to store colors as HSV and pass them to ColorEdit and ColorPicker as HSV. This comes with the "
    "added benefit that you can manipulate hue values with the picker even when saturation or value are zero.";
static const char OnlyMakesADifferenceIfThePopupIsLarger[] = "Only makes a difference if the popup is larger than the combo";
static const char TheComboFunctionIsNotGreatlyUsefulApartFrom[] = "The Combo() function is not greatly useful apart from cases were you want to embed all options in a single strings.\nFlags above don't apply to this section.";
static const char AsWithEveryWidgetInDearImguiWeNever[] =
    "As with every widget in dear imgui, we never modify values unless there is a user interaction.\n"
    "You can override the clamping limits by using Ctrl+Click to input a value.";
static const char DemonstrateUsingBeginDisabledEndDisabledAcrossOtherSections[] = "Demonstrate using BeginDisabled()/EndDisabled() across other sections.";
static const char YouCanDragFromTheColorSquares[] = "You can drag from the color squares.";
static const char Copy[] = "Copy %s";
static const char Move[] = "Move %s";
static const char Swap[] = "Swap %s";
static const char WeDonTUseTheDragAndDropApi[] =
    "We don't use the drag and drop api at all here! "
    "Instead we query when the item is held but not hovered, and order items accordingly.";
static const char CannotDropHere[] = "Cannot drop here!";
static const char ClampValueToMinMaxBoundsWhenInputManually[] = "Clamp value to min/max bounds when input manually with Ctrl+Click. By default Ctrl+Click allows going out of bounds.";
static const char ClampEvenIfMinMax00fOtherwiseDragXXX[] = "Clamp even if min==max==0.0f. Otherwise DragXXX functions don't clamp.";
static const char EnableLogarithmicEditingMorePrecisionForSmallValues[] = "Enable logarithmic editing (more precision for small values).";
static const char DisableRoundingUnderlyingValueToMatchPrecisionOfThe[] = "Disable rounding underlying value to match precision of the format string (e.g. %.3f values are rounded to those 3 digits).";
static const char DisableCtrlClickOrEnterKeyAllowingToInput[] = "Disable Ctrl+Click or Enter key allowing to input text directly into the widget.";
static const char DisableKeyboardModifiersAlteringTweakSpeedUsefulIfYou[] = "Disable keyboard modifiers altering tweak speed. Useful if you want to alter tweak speed yourself based on your own logic.";
static const char EnableWrappingAroundFromMaxToMinAndFrom[] = "Enable wrapping around from max to min and from min to max (only supported by DragXXX() functions)";
static const char HereWeAreSharingSelectionStateBetweenBothBoxes[] = "Here we are sharing selection state between both boxes.";
static const char UsingImGuiItemFlagsMixedValue[] = "Using ImGuiItemFlags_MixedValue.";
static const char TestingHowVariousTypesOfItemsAreInteractingWith[] = "Testing how various types of items are interacting with the IsItemXXX functions. Note that the bool return value of most ImGui function is generally equivalent to calling ImGui::IsItemHovered().";
static const char ThisWidgetIsOnlyHereToBeAbleTo[] = "This widget is only here to be able to tab-out of the widgets above and see e.g. Deactivated() status.";
static const char ByDefaultSelectablesUsesStyleSelectableTextAlignButItCan[] =
    "By default, Selectables uses style.SelectableTextAlign but it can be overridden on a per-item "
    "basis using PushStyleVar(). You'll probably want to always keep your default situation to "
    "left-align otherwise it becomes difficult to layout multiple items on a same line";
static const char SelectionsCanBeBuiltUsingSelectableTreeNodeOrOther[] = "Selections can be built using Selectable(), TreeNode() or other widgets. Selection state is owned by application code/data.";
static const char HoldCtrlAndClickToSelectMultipleItems[] = "Hold Ctrl and Click to select multiple items.";
static const char ThisIsRatherAdvancedAndExperimentalIfYouAre[] =
    "This is rather advanced and experimental. If you are getting started with multi-select, "
    "please don't start by looking at how to use it for a tree!\n\n"
    "Future versions will try to simplify and formalize some of this.";
static const char TreeNodeIsTechnicallySupportedButUsingThisCorrectlyIs[] = "TreeNode() is technically supported but... using this correctly is more complicated (you need some sort of linear/random access to your tree, which is suited to advanced trees setups already implementing filters and clipper. We will work toward simplifying and demoing this.\n\nFor now the tree demo is actually a little bit meaningless because it is an empty tree with only root nodes.";
static const char ApplySelectionOnMouseDownWhenClickingOnUnselected[] = "Apply selection on mouse down when clicking on unselected item, on mouse up when clicking on selected item. (Default)";
static const char PreventsDragAndDropFromBeingUsedOnMulti[] = "Prevents Drag and Drop from being used on multi-selection, but allows e.g. BoxSelect to always reselect even when clicking inside an existing selection. (Excel style behavior)";
static const char AllowDraggingAnUnselectedItemWithoutAlteringSelection[] = "Allow dragging an unselected item without altering selection.";
static const char Object[] = "Object %05d: %s";
static const char DraggingObjects[] = "Dragging %d objects";
static const char TheTextDisabledColorIsStoredInImGuiStyle[] = "The TextDisabled color is stored in ImGuiStyle.";
static const char NotAWidgetPerSeButImGuiTextFilterIsA[] = "Not a widget per-se, but ImGuiTextFilter is a helper to perform simple filtering on text strings.";
static const char YouCanUseTheImGuiInputTextFlagsCallbackResizeFacilityIfYou[] = "You can use the ImGuiInputTextFlags_CallbackResize facility if you need to wire InputTextMultiline() to a dynamic string type. See misc/cpp/imgui_stdlib.h for an example. (This is not demonstrated in imgui_demo.cpp because we don't want to include <string> in here)";
static const char FeatureIsCurrentlyInBetaPleaseReadCommentsIn[] = "Feature is currently in Beta. Please read comments in imgui.h";
static const char WhenAllowTabInputIsSetPassingThroughTheWidgetWith[] = "When _AllowTabInput is set, passing through the widget with Tabbing doesn't automatically activate it, in order to also cycling through subsequent widgets.";
static const char DisplayAllCharactersAsDisableClipboardCutAndCopy[] = "Display all characters as '*'.\nDisable clipboard cut and copy.\nDisable logging.\n";
static const char HereWeAppendEachTimeTabIsPressedSee[] =
    "Here we append \"..\" each time Tab is pressed. "
    "See 'Examples>Console' for a more meaningful demonstration of using this callback.";
static const char HereWeReplaceAndSelectTextEachTimeUp[] =
    "Here we replace and select text each time Up/Down are pressed. "
    "See 'Examples>Console' for a more meaningful demonstration of using this callback.";
static const char HereWeToggleTheCasingOfTheFirstCharacter[] = "Here we toggle the casing of the first character on every edit + count edits.";
static const char UsingImGuiInputTextFlagsCallbackResizeToWireYourCustomStringType[] =
    "Using ImGuiInputTextFlags_CallbackResize to wire your custom string type to InputText().\n\n"
    "See misc/cpp/imgui_stdlib.h for an implementation of this for std::string.";
static const char TooltipAreTypicallyCreatedByUsingAIsItemHoveredSetTooltip[] =
    "Tooltip are typically created by using a IsItemHovered() + SetTooltip() sequence.\n\n"
    "We provide a helper SetItemTooltip() function to perform the two with standards flags.";
static const char IAmAFancyTooltip[] = "I am a fancy tooltip";
static const char Curve[] = "Curve";
static const char SinTime[] = "Sin(time) = %f";
static const char IAmFollowingYouAround[] = "I am following you around.";
static const char PassingImGuiHoveredFlagsForTooltipToIsItemHoveredIsThePreferredWay[] =
    "Passing ImGuiHoveredFlags_ForTooltip to IsItemHovered() is the preferred way to standardize "
    "tooltip activation details across your application. You may however decide to use custom "
    "flags for a specific tooltip instance.";
static const char IAmAManuallyEmittedTooltip[] = "I am a manually emitted tooltip.";
static const char IAmATooltipWithNoDelay[] = "I am a tooltip with no delay.";
static const char IAmATooltipWithAShortDelaySec[] = "I am a tooltip with a short delay (%0.2f sec).";
static const char IAmATooltipWithALongDelaySec[] = "I am a tooltip with a long delay (%0.2f sec).";
static const char IAmATooltipRequiringMouseToBeStationary[] = "I am a tooltip requiring mouse to be stationary before activating.";
static const char IAmATooltipForADisabledItem[] = "I am a tooltip for a disabled item.";
static const char DefaultOptionForDrawLinesXXXIsStoredInStyleTreeLinesFlags[] = "Default option for DrawLinesXXX is stored in style.TreeLinesFlags";
static const char ManuallyImplementedSelectableNodesClickToSelectCtrlClick[] =
    "Manually implemented selectable nodes.\n"
    "Click to select, Ctrl+Click to toggle, click on arrows or double-click to open.\n\n"
    "You may also use the multi-select API (see 'Demo->Widgets->Selection State & Multi-Select') for more advanced multi-selection features.";
static const char ExtendHitAreaToAllAvailableWidthInsteadOf[] = "Extend hit area to all available width instead of allowing more items to be laid out after the node.";
static const char ReduceHitAreaToTheTextLabelAndA[] = "Reduce hit area to the text label and a bit of margin.";
static const char ForUseInTablesOnly[] = "For use in Tables only.";
static const char DrawFrameWithBackgroundEGForCollapsingHeader[] = "Draw frame with background (e.g. for CollapsingHeader)";
static const char ThisIsADragAndDropSource[] = "This is a drag and drop source";
static const char Float3Format[] = "%.3f";
static const char UseChildWindowsToBeginIntoASelfContained[] = "Use child windows to begin into a self-contained independent scrolling/clipping regions within a host window.";
static const char DragBottomBorderToResizeDoubleClickBottomBorder[] = "Drag bottom border to resize. Double-click bottom border to auto-fit to vertical contents.";
static const char StyleTheChildWindowLikeAFramedItemUse[] = "Style the child window like a framed item: use FrameBg, FrameRounding, FrameBorderSize, FramePadding instead of ChildBg, ChildRounding, ChildBorderSize, WindowPadding.";
static const char FixedWidth[] = "Fixed width.";
static const char AlignToRightEdgeMinus100[] = "Align to right edge minus 100";
static const char HalfOfAvailableWidthRightCursorPosWorksWithin[] = "Half of available width.\n(~ right-cursor_pos)\n(works within a column set)";
static const char AlignToRightEdgeMinusHalf[] = "Align to right edge minus half";
static const char AlignToRightEdge[] = "Align to right edge";
static const char BeginGroupBasicallyLocksTheHorizontalPositionForNewLine[] =
    "BeginGroup() basically locks the horizontal position for new line. "
    "EndGroup() bundles the whole group so that you can use \"item\" functions such as "
    "IsItemHovered()/IsItemActive() or SameLine() etc. on the whole group.";
static const char FirstGroupHovered[] = "First group hovered";
static const char ThisIsTestingTheVerticalAlignmentThatGetsApplied[] =
    "This is testing the vertical alignment that gets applied on text to keep it aligned with widgets. "
    "Lines only composed of text or \"small\" widgets use less vertical space than lines with framed widgets.";
static const char BaselineOfButtonWillLookMisalignedWithText[] = "Baseline of button will look misaligned with text..";
static const char WeCallAlignTextToFramePaddingToVerticallyAlignTheTextBaseline[] = "We call AlignTextToFramePadding() to vertically align the text baseline by +FramePadding.y";
static const char UseSetScrollHereYOrSetScrollFromPosYToScrollToAGiven[] = "Use SetScrollHereY() or SetScrollFromPosY() to scroll to a given vertical position.";
static const char UseSetScrollHereXOrSetScrollFromPosXToScrollToAGiven[] =
    "Use SetScrollHereX() or SetScrollFromPosX() to scroll to a given horizontal position.\n\n"
    "Because the clipping rectangle of most window hides half worth of WindowPadding on the "
    "left/right, using SetScrollFromPosX(+1) will usually result in clipped text whereas the "
    "equivalent SetScrollFromPosY(+1) wouldn't.";
static const char HorizontalScrollingForAWindowIsEnabledViaThe[] =
    "Horizontal scrolling for a window is enabled via the ImGuiWindowFlags_HorizontalScrollbar flag.\n\n"
    "You may want to also explicitly specify content width by using SetNextWindowContentWidth() before Begin().";
static const char TestHowDifferentWidgetsReactAndImpactTheWork[] =
    "Test how different widgets react and impact the work rectangle growing when horizontal scrolling is enabled.\n\n"
    "Use 'Metrics->Tools->Show windows rectangles' to visualize rectangles.";
static const char LeftUsingImGuiPushClipRectWillAlterImGuiHitTesting[] =
    "(Left) Using ImGui::PushClipRect():\n"
    "Will alter ImGui hit-testing logic + ImDrawList rendering.\n"
    "(use this if you want your clipping rectangle to affect interactions)\n\n"
    "(Center) Using ImDrawList::PushClipRect():\n"
    "Will alter ImDrawList rendering only.\n"
    "(use this as a shortcut if you are only using ImDrawList calls)\n\n"
    "(Right) Using ImDrawList::AddText() with a fine ClipRect:\n"
    "Will alter only this specific ImDrawList::AddText() rendering.\n"
    "This is often used internally to avoid altering the clipping rectangle and minimize draw calls.";
static const char HitTestingIsByDefaultPerformedInItemSubmission[] =
    "Hit-testing is by default performed in item submission order, which generally is perceived as 'back-to-front'.\n\n"
    "By using SetNextItemAllowOverlap() you can notify that an item may be overlapped by another. "
    "Doing so alters the hovering logic: items using AllowOverlap mode requires an extra frame to accept hovered state.";
static const char IAmATooltipOverAPopup[] = "I am a tooltip over a popup";
static const char ContextFunctionsAreSimpleHelpersToAssociateAPopup[] = "\"Context\" functions are simple helpers to associate a Popup to a given Item or Window identifier.";
static const char RightClickToOpenPopup[] = "Right-click to open popup";
static const char TextElementsDonTHaveStableIdentifiersSoWe[] = "Text() elements don't have stable identifiers so we need to provide one.";
static const char ShowcaseUsingAPopupIDLinkedToItemID[] = "Showcase using a popup ID linked to item ID, with the item having a changing label + stable ID using the ### operator.";
static const char UseDefaultSizingPolicyImGuiTableFlagsSizingFixedFitIfScrollXIs[] = "Use default sizing policy:\n- ImGuiTableFlags_SizingFixedFit if ScrollX is on or if host window has ImGuiWindowFlags_AlwaysAutoResize.\n- ImGuiTableFlags_SizingStretchSame otherwise.";
static const char ColumnsDefaultToWidthFixedIfResizableOrWidthAutoIf[] = "Columns default to _WidthFixed (if resizable) or _WidthAuto (if not resizable), matching contents width.";
static const char ColumnsAreAllTheSameWidthMatchingTheMaximum[] = "Columns are all the same width, matching the maximum contents width.\nImplicitly disable ImGuiTableFlags_Resizable and enable ImGuiTableFlags_NoKeepColumnsVisible.";
static const char ColumnsDefaultToWidthStretchWithWeightsProportionalToTheir[] = "Columns default to _WidthStretch with weights proportional to their widths.";
static const char ColumnsDefaultToWidthStretchWithSameWeights[] = "Columns default to _WidthStretch with same weights.";
static const char NameHeadingFormat[] = "%s:";
static const char MasterDisableFlagAlsoHideFromContextMenu[] = "Master disable flag (also hide from context menu)";
static const char DefaultForColumn0[] = "Default for column 0";
static const char DefaultForColumn02[] = "Default for column >0";
static const char DisableTheIndentingOfTreeNodesSoDemoTables[] = "Disable the indenting of tree nodes so demo tables can use the full window width.";
static const char UsingTableNextRowCallingTableSetColumnIndexBeforeEachCellInA[] = "Using TableNextRow() + calling TableSetColumnIndex() _before_ each cell, in a loop.";
static const char UsingTableNextRowCallingTableNextColumnBeforeEachCellManually[] = "Using TableNextRow() + calling TableNextColumn() _before_ each cell, manually.";
static const char OnlyUsingTableNextColumnWhichTendsToBeConvenientFor[] =
    "Only using TableNextColumn(), which tends to be convenient for tables where every cell contains "
    "the same type of contents.\n This is also more similar to the old NextColumn() function of the "
    "Columns API, and provided to facilitate the Columns->Tables API transition.";
static const char ImGuiTableFlagsBordersImGuiTableFlagsBordersInnerVImGuiTableFlagsBordersOuterVImGuiTableFlagsBordersInnerHImGuiTableFlags[] = "ImGuiTableFlags_Borders\n = ImGuiTableFlags_BordersInnerV\n | ImGuiTableFlags_BordersOuterV\n | ImGuiTableFlags_BordersInnerH\n | ImGuiTableFlags_BordersOuterH";
static const char DisableVerticalBordersInColumnsBodyBordersWillAlways[] = "Disable vertical borders in columns Body (borders will always appear in Headers)";
static const char UsingTheResizableFlagAutomaticallyEnablesTheBordersInnerVFlag[] =
    "Using the _Resizable flag automatically enables the _BordersInnerV flag as well, "
    "this is why the resize borders are still showing when unchecking this.";
static const char UsingResizableSizingFixedFitFlagsFixedWidthColumnsGenerallyMakes[] =
    "Using _Resizable + _SizingFixedFit flags.\n"
    "Fixed-width columns generally makes more sense if you want to use horizontal scrolling.\n\n"
    "Double-click a column border to auto-fit the column to its contents.";
static const char UsingTableSetupColumnToAlterResizingPolicyOnAPer[] =
    "Using TableSetupColumn() to alter resizing policy on a per-column basis.\n\n"
    "When combining Fixed and Stretch columns, generally you only want one, maybe two trailing columns to use _WidthStretch.";
static const char ClickAndDragColumnHeadersToReorderColumnsRight[] =
    "Click and drag column headers to reorder columns.\n\n"
    "Right-click on a header to open a context menu.";
static const char DisableVerticalBordersInColumnsBodyUntilHoveredFor[] = "Disable vertical borders in columns Body until hovered for resize (borders will always appear in Headers)";
static const char WeOftenWantOuterPaddingActivatedWhenAnyUsing[] =
    "We often want outer padding activated when any using features which makes the edges of a column visible:\n"
    "e.g.:\n"
    "- BorderOuterV\n"
    "- any form of row selection\n"
    "Because of this, activating BorderOuterV sets the default to PadOuterX. "
    "Using PadOuterX or NoPadOuterX you can override the default.\n\n"
    "Actual padding values are using style.CellPadding.\n\n"
    "In this demo we don't show horizontal borders to emphasize how they don't affect default horizontal padding.";
static const char EnableOuterMostPaddingDefaultIfImGuiTableFlagsBordersOuterVIs[] = "Enable outer-most padding (default if ImGuiTableFlags_BordersOuterV is set)";
static const char DisableOuterMostPaddingDefaultIfImGuiTableFlagsBordersOuterVIs[] = "Disable outer-most padding (default if ImGuiTableFlags_BordersOuterV is not set)";
static const char DisableInnerPaddingBetweenColumnsDoubleInnerPaddingIf[] = "Disable inner padding between columns (double inner padding if BordersOuterV is on, single inner padding if BordersOuterV is off)";
static const char SettingStyleCellPaddingTo00OrACustom[] = "Setting style.CellPadding to (0,0) or a custom value.";
static const char ThisSectionAllowsYouToInteractAndSeeThe[] =
    "This section allows you to interact and see the effect of various sizing policies "
    "depending on whether Scroll is enabled and the contents of your columns.";
static const char BeMindfulThatUsingRightAlignmentEGSize[] =
    "Be mindful that using right-alignment (e.g. size.x = -FLT_MIN) creates a feedback loop "
    "where contents width can feed into auto-column width can feed into contents width.";
static const char DisableDistributingRemainderWidthToStretchedColumnsWidthAllocation[] = "Disable distributing remainder width to stretched columns (width allocation on a 100-wide table with 3 columns: Without this flag: 33,33,34. With this flag: 33,33,33). With larger number of columns, resizing will appear to be less smooth.";
static const char HereWeActivateScrollYWhichWillCreateAChild[] =
    "Here we activate ScrollY, which will create a child window container to allow hosting scrollable contents.\n\n"
    "We also demonstrate using ImGuiListClipper to virtualize the submission of many items.";
static const char WhenScrollXIsEnabledTheDefaultSizingPolicyBecomes[] =
    "When ScrollX is enabled, the default sizing policy becomes ImGuiTableFlags_SizingFixedFit, "
    "as automatically stretching columns doesn't make much sense with horizontal scrolling.\n\n"
    "Also note that as of the current version, you will almost always want to enable ScrollY along with ScrollX, "
    "because the container window won't automatically extend vertically to fix contents "
    "(this may be improved in future versions).";
static const char ShowcaseUsingStretchColumnsScrollXTogetherThisIsRather[] =
    "Showcase using Stretch columns + ScrollX together: "
    "this is rather unusual and only makes sense when specifying an 'inner_width' for the table!\n"
    "Without an explicit value, inner_width is == outer_size.x and therefore using Stretch columns "
    "along with ScrollX doesn't make sense.";
static const char UsingTableSetupColumnToSetupDefaultWidth[] = "Using TableSetupColumn() to setup default width.";
static const char UsingTableSetupColumnToSetupExplicitWidthUnlessNoKeepColumnsVisibleIs[] =
    "Using TableSetupColumn() to setup explicit width.\n\nUnless _NoKeepColumnsVisible is set, "
    "fixed columns with set width may still be shrunk down if there's not enough space in the host.";
static const char ThisDemonstratesEmbeddingATableIntoAnotherTableCell[] = "This demonstrates embedding a table into another table cell.";
static const char YouCanPassAMinRowHeightToTableNextRow[] =
    "You can pass a 'min_row_height' to TableNextRow().\n\nRows are padded with 'style.CellPadding.y' on top and bottom, "
    "so effectively the minimum row height will always be >= 'style.CellPadding.y * 2.0f'.\n\n"
    "We cannot honor a _maximum_ row height as that would require a unique clipping rectangle per row.";
static const char ShowcaseUsingSameLine00ToShareCurrentLine[] =
    "Showcase using SameLine(0,0) to share Current Line Height between cells.\n\n"
    "Please note that Tables Row Height is not the same thing as Current Line Height, "
    "as a table cell may contains multiple lines.";
static const char ShowcaseAlteringCellPaddingYBetweenRowsNoteThatCellPadding[] = "Showcase altering CellPadding.y between rows. Note that CellPadding.x is locked for the entire table.";
static const char MakeOuterWidthAutoFitToColumnsOverridingOuter[] = "Make outer width auto-fit to columns, overriding outer_size.x value.\n\nOnly available when ScrollX/ScrollY are disabled and Stretch columns are not used.";
static const char MakeOuterHeightStopExactlyAtOuterSizeY[] = "Make outer height stop exactly at outer_size.y (prevent auto-extending table past the limit).\n\nOnly available when ScrollX/ScrollY are disabled. Data below the limit will be clipped and not visible.";
static const char ImGuiTableFlagsRowBgAutomaticallySetsRowBg0ToAlternativeColorsPulled[] = "ImGuiTableFlags_RowBg automatically sets RowBg0 to alternative colors pulled from the Style.";
static const char TargetRowBg0ToOverrideTheAlternatingOddEvenColors[] = "Target RowBg0 to override the alternating odd/even colors,\nTarget RowBg1 to blend with them.";
static const char WeAreColorizingCellsToB1C2Here[] = "We are colorizing cells to B1->C2 here.";
static const char UsefulIfYouKnowThatYouArenTDisplaying[] = "Useful if you know that you aren't displaying contents in other columns";
static const char SeeColumnsFlagsSectionToConfigureHowIndentationIs[] = "See \"Columns flags\" section to configure how indentation is applied to individual columns.";
static const char ShowcaseUsingPushItemWidthAndHowItIsPreservedOn[] =
    "Showcase using PushItemWidth() and how it is preserved on a per-column basis.\n\n"
    "Note that on auto-resizing non-resizable fixed columns, querying the content width for "
    "e.g. right-alignment doesn't make sense.";
static const char GivingAccessToSomeImGuiStyleValueInThisDemo[] = "Giving access to some ImGuiStyle value in this demo for convenience.";
static const char ByDefaultRightClickingOverATableHeadersRowTableHeaderLine[] =
    "By default, right-clicking over a TableHeadersRow()/TableHeader() line will open the default context-menu.\n"
    "Using ImGuiTableFlags_ContextMenuInBody we also allow right-clicking over columns body.";
static const char DemonstrateMixingTableContextMenuOverHeaderItemContext[] =
    "Demonstrate mixing table context menu (over header), item context button (over button) "
    "and custom per-column context menu (over column body).";
static const char MultipleTablesWithTheSameIdentifierWillShareTheir[] = "Multiple tables with the same identifier will share their settings, width, visibility, order etc.";
static const char WhenSortingIsEnabledHoldShiftWhenClickingHeaders[] = "When sorting is enabled: hold shift when clicking headers to sort on multiple column. TableGetSortSpecs() may return specs where (SpecsCount > 1).";
static const char WhenSortingIsEnabledAllowNoSortingDisableDefault[] = "When sorting is enabled: allow no sorting, disable default sorting. TableGetSortSpecs() may return specs where (SpecsCount == 0).";
static const char InTheAdvancedDemoWeOverrideThePolicyOf[] = "In the Advanced demo we override the policy of each column so those table-wide settings have less effect that typical.";
static const char OnlyAvailableIfScrollXIsDisabled[] = "Only available if ScrollX is disabled.";
static const char DisableClippingRectangleForEveryIndividualColumnsReduceDraw[] = "Disable clipping rectangle for every individual columns (reduce draw command count, items will be able to overflow into other columns). Generally incompatible with ScrollFreeze options.";
static const char EnableAngledHeaderOnAllColumnsBestEnabledOnSelected[] = "Enable AngledHeader on all columns. Best enabled on selected narrow columns (see \"Angled headers\" section of the demo).";
static const char IfScrollingIsDisabledScrollXAndScrollYNotSet[] =
    "If scrolling is disabled (ScrollX and ScrollY not set):\n"
    "- The table is output directly in the parent window.\n"
    "- OuterSize.x < 0.0f will right-align the table.\n"
    "- OuterSize.x = 0.0f will narrow fit the table unless there are any Stretch columns.\n"
    "- OuterSize.y then becomes the minimum size for the table, which will extend vertically if there are more rows (unless NoHostExtendY is set).";
static const char SpecifyHeightOfTheSelectableItem[] = "Specify height of the Selectable item.";
static const char ColumnsIsAnOldAPIPreferUsingTheMore[] = "Columns() is an old API! Prefer using the more flexible and powerful BeginTable() API!";
static const char ThisIsASimplifiedViewSeeMoreDetailedInput[] =
    "This is a simplified view. See more detailed input state:\n"
    "- in 'Tools->Metrics/Debugger->Inputs'.\n"
    "- in 'Tools->Debug Log->IO'.";
static const char TheValueOfIoWantCaptureMouseAndIoWantCaptureKeyboardAre[] =
    "The value of io.WantCaptureMouse and io.WantCaptureKeyboard are normally set by Dear ImGui "
    "to instruct your application of how to route inputs. Typically, when a value is true, it means "
    "Dear ImGui wants the corresponding inputs and we expect the underlying application to ignore them.\n\n"
    "The most typical case is: when hovering a window, Dear ImGui set io.WantCaptureMouse to true, "
    "and underlying application should ignore mouse inputs (in practice there are many and more subtle "
    "rules leading to how those flags are set).";
static const char HoveringTheColoredCanvasWillOverrideIoWantCaptureXXXFields[] =
    "Hovering the colored canvas will override io.WantCaptureXXX fields.\n"
    "Notice how normally (when set to none), the value of io.WantCaptureKeyboard would be false when hovering "
    "and true when clicking.";
static const char YourApplicationCanRenderADifferentMouseCursorBased[] =
    "Your application can render a different mouse cursor based on what ImGui::GetMouseCursor() returns. "
    "If software cursor rendering (io.MouseDrawCursor) is set ImGui will draw the right cursor for you, "
    "otherwise your backend needs to handle it.";
static const char ItemWonTBeCycledThroughWhenUsingTAB[] = "Item won't be cycled through when using TAB or Shift+Tab.";
static const char IMASSERTCallsAssertByDefaultCompilingWithNDEBUG[] = "IM_ASSERT() calls assert() by default. Compiling with NDEBUG will usually strip out assert() to nothing, which is NOT recommended because we use asserts to notify of programmer mistakes!";
static const char WhenIoConfigDpiScaleFontsIsSetThisValueIsAutomatically[] = "When io.ConfigDpiScaleFonts is set, this value is automatically overwritten.";
static const char SaveRevertInLocalNonPersistentStorageDefaultColors[] =
    "Save/Revert in local non-persistent storage. Default Colors definition are not affected. "
    "Use \"Export\" below to save them somewhere.";
static const char OverlineIsOnlyDrawnOverTheSelectedTabWhen[] = "Overline is only drawn over the selected tab when ImGuiTabBarFlags_DrawSelectedOverline is set.";
static const char ExperimentalTreeLinesMayNotWorkInAllSituations[] = "[Experimental] Tree lines may not work in all situations (e.g. using a clipper) and may incurs slight traversal overhead.\n\nImGuiTreeNodeFlags_DrawLinesFull is faster than ImGuiTreeNodeFlags_DrawLinesToNode.";
static const char AlignmentAppliesWhenAButtonIsLargerThanIts[] = "Alignment applies when a button is larger than its text content.";
static const char AlignmentAppliesWhenASelectableIsLargerThanIts[] = "Alignment applies when a selectable is larger than its text content.";
static const char ApplyToRegularWindowsAmountWhichWeEnforceTo[] = "Apply to regular windows: amount which we enforce to keep visible when moving near edges of your screen.";
static const char ApplyToEveryWindowsMenusPopupsTooltipsAmountWhere[] = "Apply to every windows, menus, popups, tooltips: amount where we avoid displaying contents. Adjust if you cannot see the edges of your screen (e.g. on a TV where scaling has not been configured).";
static const char InTheColorListLeftClickOnColorSquare[] =
    "In the color list:\n"
    "Left-click on color square to open color picker,\n"
    "Right-click to open edit options menu.";
static const char FlashGivenColorToIdentifyPlacesWhereItIs[] = "Flash given color to identify places where it is used.";
static const char WhenDisablingAntiAliasingLinesYouLlProbablyWant[] = "When disabling anti-aliasing lines, you'll probably want to disable borders in your style as well.";
static const char FasterLinesUsingTextureDataRequireBackendToRender[] = "Faster lines using texture data. Require backend to render with bilinear filtering (not point/nearest filtering).";
static const char RRadiusNApproxNumberOfSegments[] = "(R = radius, N = approx number of segments)";
static const char RMMMNMMM[] = "R: MMM\nN: MMM";
static const char RN[] = "R: %.f\nN: %d";
static const char WhenDrawingCirclePrimitivesWithNumSegments0Tessellation[] = "When drawing circle primitives with \"num_segments == 0\" tessellation will be calculated automatically.";
static const char AdditionalAlphaMultiplierForDisabledItemsMultiplyOverCurrent[] = "Additional alpha multiplier for disabled items (multiply over current value of Alpha).";
static const char MainAreaEntireViewportWorkAreaEntireViewportMinus[] = "Main Area = entire viewport,\nWork Area = entire viewport minus sections used by the main menu bars, task bars etc.\n\nEnable the main-menu bar in Examples menu to see the difference.";
static const char TheBackgroundDrawListWillBeRenderedBelowEvery[] = "The Background draw list will be rendered below every Dear ImGui windows.";
static const char TheForegroundDrawListWillBeRenderedOverEvery[] = "The Foreground draw list will be rendered over every Dear ImGui windows.";
static const char ThisIsMostlyExposedToFacilitateUnderstandingThatA[] = "This is mostly exposed to facilitate understanding that a DockSpace() is _inside_ a window.";
static const char UseCtrlWheelToZoom[] = "Use Ctrl+Wheel to zoom";
static const char Assets[] = "%d assets";
}
// SpecVroom application wording (REQ.IMGU.ARC.NFUN.00120 / .00130): every static
// tooltip string and every dynamic tooltip format template used by the app windows
// lives here, so no window hard-codes tooltip wording. Printf templates keep the
// runtime values in argument positions; {name} templates are substituted by
// SvImGui::Tooltips::Detail::Format through the App::Format helper.
namespace App
{
// ---- Console window
static const char ClearConsole[] = "Clear the console (removes every logged message)";

// ---- Comparison window
static const char FilterColumn[] = "Filter this column.\n\"a\": contains a   \"a,b\": contains a or b   \"-a\": does not contain a";
static const char StatusHintFormat[] = "%s\nClick several to show their rows together.";
static const char ShowAddedRows[] = "Show the added rows.";
static const char ShowRemovedRows[] = "Show the removed rows.";
static const char ShowModifiedRows[] = "Show the modified rows.";
static const char ShowUnchangedRows[] = "Show the unchanged rows.";
static const char SelectInOverview[] = "Selects, in the Overview table, the rows shown here (type and column filters applied).\nOnly the ids are passed: the Overview selects the rows with those ids in the version it shows.";
static const char SendToTerminal[] = "Same selection in the Overview, which then keeps only those rows (\"Hide unselected\"),\nand the structure is ticked in the Terminal's \"Include Data\": the AI gets these rows.\nUntick \"Hide unselected\" in the Overview to go back to every row.";

// ---- Overview window
static const char ProjectFilterCombo[] = "Project: only its modules are listed in the next drop down.\nThe filter box accepts \"abc\", \"abc,def\" and \"-abc\".";
static const char EditsCannotBeSavedFormat[] = "The edits cannot be saved in version \"%s\": %s";
static const char DiscardChanges[] = "Forgets everything that has not been applied yet:\nthe edited, added and deleted rows, the typed version and the changes of the projects / modules made in Settings > Projects & Modules.";
static const char VersionProblemFormat[] = "Version: %s";
static const char VersionWrittenFormat[] = "Version the next Apply writes: %s.\n%s";
static const char VersionFrozen[] = "It is frozen: it cannot be updated.";
static const char VersionExists[] = "It exists: Apply updates it.";
static const char VersionCreated[] = "It does not exist yet: Apply creates it (same major version as an older one: only the changed rows are stored; new major version: all the rows).";
static const char FreezeFrozen[] = "This version is frozen.";
static const char FreezeReady[] = "Freezes the version: it can not be updated anymore.";
static const char FreezeBlocked[] = "Needs an existing version and no pending changes (press Apply first).";
static const char ShowSelectedRows[] = "Shows only the rows that are selected now (select some rows first).\nThe rows that are hidden are not sent to the Terminal (Include Data) and are not drawn in the Graph.\nUntick it to see every row again (the column filters keep working).";
static const char ImportCsv[] = "Adds the lines of a CSV file as new rows.\nOnly the columns of the file that match a column of the table are read.";
static const char PasteClipboard[] = "Adds the lines copied from a spreadsheet as new rows (Ctrl+Shift+V).\nTo paste over existing cells click the first cell and press Ctrl+V.";
static const char ExportCsv[] = "Saves the rows shown (column filters and sort applied) to a CSV file.";
static const char VersionLocked[] = "Apply the pending edits before loading another version.";
static const char VersionLoaded[] = "Versions of the module. The one picked is loaded: its first table (same major version) with the later ones laid on top.";
static const char CompareTo[] = "Compares the version shown with the one picked on the right.\nThe earliest of the two is the base.";
static const char FilteredFormat[] = "Filtered: %s";

// ---- Graph window
static const char StructuresCombo[] = "Structures shown in the graph. Each one has its own node border color.\nOnly the rows that pass the filters of the Overview are used.";
static const char PickNodeColor[] = "Click to choose the color of the nodes of this structure";
static const char NoOverlap[] = "Pushes nodes apart when they touch (after expanding / collapsing a node, a drag...).\nThe update rate, gap, passes and easing speed are in Settings > Graph.";
static const char HideUnlinked[] = "Hides the nodes that have no link to draw.\nA link of a member that is unchecked in the legend does not count.";
static const char FindHighlight[] = "Highlights (bright, thicker border) the nodes that hold this text in any of their fields.\nNot case sensitive.";
static const char DanglingRefsFormat[] = "%d reference(s) to ids that are not shown (missing, filtered out or in an unchecked structure) were ignored";
static const char HideMembers[] = "Hide the members";
static const char ShowMembers[] = "Show all the members";
static const char StructureFormat[] = "Structure: %s";
static const char ValuePreview[] = "%s";

// ---- Settings window (row tooltips)
static const char ServerAddress[] = "Host name or IP address, or a full address:\n  192.168.1.20\n  https://api.openai.com\n  https://openrouter.ai/api/v1  (base path of the host)";
static const char PortHint[] = "0 = the default port of the address scheme (80 for http, 443 for https).\nA port written inside the address (host:port) wins over this field.";
static const char RemoteLooksForFormat[] = "Reaches the remote location with the user name and password below and looks for %s.\nNothing is written.";
static const char BackupRemoteLists[] = "Reaches the remote folder with the user name and password below and lists it.\nNothing is written.";
static const char BackupCompare[] = "Compares the local folder with the remote one, folder by folder (name and size of the files, recursively).\nNothing is written. The result is shown in the Backup window: green = same, yellow = different.";
static const char ProjectConcept[] = "A project is a named container of modules.\nSelect one to see its modules below and to add modules to it (click it again to unselect it).";
static const char ModulesConcept[] = "The modules are what the Overview shows (one set of tables each).\nA module belongs to one or more projects.\nA removed module keeps its data in the database: adding a module of the same name again brings it back.";
static const char ModuleProjectsConcept[] = "The projects the selected module belongs to. A module needs at least one.";
static const char ModuleNeedsProject[] = "A module needs at least one project: tick another one first.";
static const char ModuleNotPossibleFormat[] = "Not possible: %s would be left without project.\nMove %s to another project first (Module Projects).";
static const char InstructionsForMembers[] = "Instructions given to the AI for one member of a structure, only for the selected module,\nin addition to the description of the member (Settings > Structures).\nThey are sent with the table data (Terminal > Include Data).";
static const char MemberTypeDescriptionFormat[] = "%s%s%s%s";
static const char TickToAddMemberInstructions[] = "\n\nTick to add instructions for this member in this module.";
static const char ArchiveProject[] = "Hides the selected project (and its notes) in the other windows.\nNothing is deleted from the files or the database. Archived projects are listed below, where they can be restored.";
static const char UpdateServerUrl[] = "Folder of the update server, e.g. https://example.com/specvroom/ or C:\\Updates\\\nThe program reads <path>/latest.json and downloads/copies the exe named inside it from the same folder.\nSupports HTTP/HTTPS URLs and local Windows paths (C:\\... or \\\\server\\share\\...).";
static const char AutoUpdate[] = "Check for a new version while the splash screen is shown and install it automatically.\nHelp > Check for updates works without it.";
static const char FontSize[] = "Size of the font used by every window of the application. The change is shown at once; Apply keeps it for the next sessions.";
static const char CsvFolder[] = "Folder the CSV import / export dialogs of the Overview window start in";
static const char ChatHistoryFolder[] = "Every chat exchange is appended to <folder>/<target>_<model>_<date time>.txt\nA new file is started with every application session and whenever the model changes";
static const char ConsoleLogsFolder[] = "The console messages are written to <folder>/ConsoleLog_<session date>.log";
static const char NotesLocalRequired[] = "REQUIRED. Folder of the local copy of the notes (Browse... or type a path). It is created when it does not exist.";
static const char NotesRemoteOptional[] = "Optional second copy on a server: https://host/folder, http://host/folder, ftp://host/folder, ftps://host/folder or sftp://host/folder\n<folder>/Notes.snt is read and written (or the URL itself when it ends with .snt). Leave empty to work with the local copy only.\nsftp: sftp://host/folder is an absolute path on the server, sftp://host/~/folder is relative to the home folder of the user.\nPlain http and ftp send the password in clear text: prefer https, ftps or sftp.";
static const char SiLocalRequired[] = "REQUIRED. Folder of the local copy of the SI data, in the file SI.ssi (Browse... or type a path). It is created when it does not exist.\nIt can be the same folder as the one of the notes: the notes are kept in Notes.snt, the SI data in SI.ssi.";
static const char SiRemoteOptional[] = "Optional second copy on a server: https://host/folder, http://host/folder, ftp://host/folder, ftps://host/folder or sftp://host/folder\n<folder>/SI.ssi is read and written (or the URL itself when it ends with .ssi). Leave empty to work with the local copy only.\nIt can be the same location as the one of the notes (Notes.snt and SI.ssi are different files).\nPlain http and ftp send the password in clear text: prefer https, ftps or sftp.";
static const char RemoteUserName[] = "Login of the REMOTE location (http[s] Basic, ftp[s], sftp). Optional: leave empty when it needs none.";
static const char RemotePassword[] = "Password of the REMOTE location (http[s] Basic, ftp[s], sftp). Optional: leave empty when it needs none.";
static const char BackupRemoteUserName[] = "Login of the REMOTE folder. Optional: leave empty when it needs none.";
static const char BackupRemotePassword[] = "Password of the REMOTE folder. Optional: leave empty when it needs none.";
static const char AttachmentsLocation[] = "Folder that holds the attachments of the notes: one sub folder per note, named after the Uid of the note (Uid column of the Notes window).\nThe sub folder is created when the \"Attachments\" button of the Notes window is used. Local folder (not synchronized with the remote location).";
static const char BackupLocalFolder[] = "Folder of the local copy (Browse... or type a path). It is the root of the left tree of the Backup window.";
static const char GraphUpdateRate[] = "How many times per second the node positions are recalculated.\nThe nodes always glide smoothly towards the result, so a low value only makes them react later:\nuse it on slow machines / with many nodes.";
static const char GraphNodeGap[] = "Pixels kept between the borders of two nodes.";
static const char GraphSolverPasses[] = "Relaxation passes per update. More passes separate crowded nodes in fewer updates, at a higher cost per update.";
static const char GraphEasingSpeed[] = "How fast the nodes glide to their new position (1/s). Higher = snappier, lower = slower and softer.";
static const char BackupRemoteFolder[] = "Remote copy: https://host/folder, http://host/folder, ftp://host/folder, ftps://host/folder or sftp://host/folder\nhttp / https must be a WebDAV folder (a plain web server cannot list, upload or delete files).\nftp: ftp://host/folder is relative to the login folder, ftp://host//folder is absolute.\nsftp: sftp://host/folder is an absolute path on the server, sftp://host/~/folder is relative to the home folder of the user.\nPlain http and ftp send the password in clear text: prefer https, ftps or sftp.";

// ---- Backup window
static const char ReadLocalAgain[] = "Reads the local folders again (and forgets the colors of the last comparison).";
static const char CheckDifferences[] = "Compares the local folder with the remote one (name and size of the files, recursively). The remote is read in one go\nwhen the server allows it (WebAPI, or WebDAV). Nothing is written.";
static const char AutoCheck[] = "Checks the differences by itself: when the remote folder is reached, when the folders are read\nfor the first time and after every copy / delete.";
static const char FolderDeltaFormat[] = "Local: %s\nRemote: %s\nDelta = local - remote (+ : the local folder is bigger).";
static const char FolderIdentical[] = "Identical to the remote folder (including every sub folder).";
static const char FolderDifferent[] = "Different from the remote folder (missing, other content, or a different sub folder).";
static const char DelLocal[] = "Delete the selected item(s) of the local table.";
static const char CopyToRemote[] = "Copy the selected item(s) of the local table to the same folder on the remote.";
static const char MoveToLocal[] = "Move the selected item(s) of the remote table to the local folder.";
static const char CopyToLocal[] = "Copy the selected item(s) of the remote table to the same folder locally.";
static const char DelRemote[] = "Delete the selected item(s) of the remote table.";
static const char SyncCurrent[] = "Synchronizes the selected folder and everything below it: files missing on one side are copied to the other,\nand when a file differs the newer version replaces the older one. Nothing is deleted.";
static const char SyncAll[] = "Same as \"Sync current\", for the whole local folder.";

// ---- Terminal window
static const char RemoveFile[] = "Remove this file";
static const char AttachedFileFormat[] = "%s%s";
static const char AttachedFileSkipped[] = "\n\nThe selected model does not accept this: it will be skipped.";
static const char IncludeData[] = "Choose the structure tables whose data is appended (as JSON, with the database id of every row)\nto the system prompt of every prompt sent, so the AI can work on them.\nThe column filters of each table are applied to that table: only the filtered rows are sent.\nWhen the AI answers with JSON rows of these structures they can be loaded in the tables.";
static const char StageChanges[] = "Loads the changes of this text in the table of the Overview window.\nNothing is written to the database until you press Apply there.";
static const char PromptHistoryFormat[] = "The last %d prompts (kept between sessions).\nIn the editor: Ctrl+Up / Ctrl+Down.";
static const char PromptHistoryEntry[] = "%s";
static const char ContextBytes[] = "System prompt + conversation + the text being typed.\nThe token count is an estimate (4 bytes per token).";
static const char RefreshContext[] = "Reads the context size from the server again\n(after loading / reloading the model in LM Studio, for instance).";
static const char ShowContext[] = "Opens a window with the complete text of the context:\nsystem prompt, instructions, data and conversation.";
static const char EnableThinking[] = "Asks the model to think before answering (only models/servers that support it).";
static const char ShowThinking[] = "Shows the thought process of the model in the conversation.";
static const char MarkdownToggle[] = "Shows headings, lists, code blocks, bold / italic and links of the replies with the Markdown formatting removed / colored.\nUntick it to see the reply exactly as the AI wrote it.";
static const char LoadChat[] = "Continues a discussion saved in a chat history file\n(Settings > General > Chat History): its prompts and replies become the\nconversation and the next prompt sends them as context.\nDropping the file on the Files zone only attaches it as a document.";
static const char AIEditStatus[] = "%s";
static const char StageAIChanges[] = "Loads the changes in the table of the Overview window:\nnew rows, edited cells (yellow) and rows to delete (red).\nNothing is written to the database until you press Apply there.\n\nSelect text in the conversation to load only that part.";
static const char EditReply[] = "Opens the selection (or the JSON of the last reply) in an editor, to fix it\nand load it in the table from there.";
// Modality row of the Files panel (the name is the row label, the tip is the modality wording)
static const char ModalityText[] = "Plain text prompts.";
static const char ModalityDocs[] = "Text based files (txt, md, csv, json, source code ...): their text is put in the prompt.\nWorks with every model. PDF / Word files are not supported.";
static const char ModalityImageKnown[] = "Image input (vision model).";
static const char ModalityImageUnknown[] = "The server does not report it. Tick \"It accepts images\" in the Files section if the model does.";
static const char ModalityAudioKnown[] = "Audio input (wav / mp3).";
static const char ModalityAudioUnknown[] = "The server does not report it. Tick \"It accepts audio\" in the Files section if the model does.";

// ---- SI window
static const char SwitchToEditorNoHighlight[] = "Switches to the editor (it cannot highlight the matches).";
static const char CopyWholeText[] = "Copies the whole text.";
static const char ReadOnlyViewHighlight[] = "Read only view: the matches of the filter are highlighted.";
static const char AddObjectFormat[] = "Adds a new %s and selects it.";
static const char RemoveObjects[] = "Removes the selected objects (asks first).";
static const char UnselectObjects[] = "Unselects every object of this list.";
static const char LinkObjects[] = "Links every selected topic with every selected property.";
static const char UnlinkObjects[] = "Removes the links between the selected topics and the selected properties.";
static const char SiSearchFilter[] = "Lists only the objects whose title or text contains the text, in ALL the lists (not case sensitive).\nA phrase works too. \"a,b\": contains a or b   \"-a\": does not contain a.\nThe matches are highlighted in the read only view of the text.";
static const char ClearFilter[] = "Clears the filter.";
static const char SiSyncNow[] = "Synchronizes now: saves the pending changes, reads the local copy again and merges the remote copy (when there is one).\nChanges made on another computer only arrive this way (or when the remote copy is retried after a failure).";
static const char CancelAiRequest[] = "Cancels the request to the AI.";
static const char CancelStoppedRequest[] = "Cancels the request to the AI. Nothing is proposed from a stopped request.";
static const char SiAiButtons[] = "SI: the \"SI System\" prompt of Settings > SI.\nShadow: the \"Shadow System\" prompt of Settings > SI.\nThe reply is shown in the Terminal window. The changes it proposes go to the \"AI changes\" list: nothing is applied by itself.";
static const char SendToAi[] = "Sends the selected objects of the four lists (with their topic / property links) to the AI as one JSON object,\nwith the system prompt chosen by the radio buttons.";
static const char HidePanel[] = "Hides the panel; the changes stay in the list (\"Show AI changes\" under the widgets).";
static const char SwitchToEditorHighlight[] = "Switches to the editor (it cannot show the links or highlight the matches).";
static const char CopyWholeNote[] = "Copies the whole text of the note.";
static const char ReadOnlyViewLinks[] = "Read only view: the links can be clicked, the matches of the search are highlighted.";

// ---- Notes window
static const char NotesPriorityMarker[] = "Priority: blue = low, yellow = medium, red = high.\nEffort: the more intense the color, the bigger the effort (20 % .. 100 % saturation);\nlow efforts have a slight green tint, extreme efforts a brown one.";
static const char NotesContentSearch[] = "Lists only the notes whose contents contain the text (not case sensitive).\nA phrase works too. \"a,b\": contains a or b   \"-a\": does not contain a.\nThe matches are highlighted in the Contents tab.";
static const char ClearSearch[] = "Clears the search.";
static const char ShowHiddenNotes[] = "Also lists the hidden notes (dimmed). Hide / Unhide is in the panel on the right.";
static const char NotesAiButtons[] = "AI clean: the selected notes + the \"Clean System\" prompt (Settings > General > Notes).\nAI merge: two or more selected notes + the \"Merge System\" prompt.\nAI Json: ONLY the JSON text of the selected notes is sent; the reply is shown in the Terminal window and nothing is proposed.";
static const char SendNotesToAi[] = "Sends the selected notes to the AI as chosen with the radio buttons above.\nAI clean / AI merge: the proposed changes go to the \"AI changes\" tab, nothing is changed before you apply them.\nAI Json: only the notes JSON is sent, the answer is only shown in the Terminal window.";
static const char DuplicateNotes[] = "Makes a copy of the selected note(s). The copies become the selection.";
static const char HiddenNotesNotListed[] = "Hidden notes are not listed unless \"Show hidden\" is checked.";
static const char NotesSyncNow[] = "Synchronizes now: saves the pending changes, reads the local copy again and merges the remote copy (when there is one).\nChanges made on another computer only arrive this way (or when the remote copy is retried after a failure).";
static const char UidFormat[] = "%s\n(right click: copy the Uid)";
static const char UidLinkFormat[] = "%s\nClick: open   Right click: more";
static const char SplitterResize[] = "Drag to resize the lower section. Double click: default size.";
static const char AttachmentsFolderName[] = "Name of the attachments folder of this note.\nClick to copy.";
static const char NotesModuleEmpty[] = "Optional: the module this note is about (every module is listed: the note has no project).";
static const char NotesModuleHasProject[] = "Optional: the module this note is about (the modules of the project of the note).";
static const char DueDateToday[] = "Sets the due date to today. Change it afterwards with the date picker.";
static const char ClearDueDates[] = "Removes the due date of all the selected notes.";
static const char PrecedenceExplanation[] = "Only TODO notes have a computed precedence, the other notes have 0.\nOne number (10..100, higher = more important) combining priority, effort and due date.\nPriority: Low 10, Medium 25, High 40 points.\nDue date: up to 45 points, halving every week before the deadline; the effort moves the\ndeadline earlier (Medium 2, High 7, Extreme 21 days). Overdue notes get up to 15 more.";
// Dynamic format templates (REQ.IMGU.ARC.NFUN.00130). Printf templates keep the
// runtime values in argument positions; the {name} template is substituted with
// SvImGui::Tooltips::App::Format (never printf).
static const char PriorityEffortFormat[] = "Priority: %s\nEffort: %s";
static const char MarkerPriorityEffortFormat[] = "{priority}\n{effort}";
static const char TextFormat[] = "%s"; // runtime text passed through unchanged (dynamic tooltip, REQ.IMGU.ARC.NFUN.00130)

}
namespace Detail
{
#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
typedef std::string_view TextView;
#else
typedef std::string TextView;
#endif
inline std::string Format(TextView pattern,
                          TextView key1, TextView value1,
                          TextView key2, TextView value2)
{
    std::string result;
    for (std::size_t i = 0; i < pattern.size();)
    {
        if (pattern.substr(i, key1.size()) == key1)
        {
            result.append(value1);
            i += key1.size();
        }
        else if (pattern.substr(i, key2.size()) == key2)
        {
            result.append(value2);
            i += key2.size();
        }
        else result.push_back(pattern[i++]);
    }
    return result;
}
}
// Substitutes {key1}/{key2} placeholders in pattern (REQ.IMGU.ARC.NFUN.00130).
// The substitution itself lives in Detail::Format above; the runtime values are
// passed as data, never as format strings or markdown.
namespace App
{
inline std::string Format(const char *pattern, const char *key1, const char *value1,
                          const char *key2, const char *value2)
{
    return SvImGui::Tooltips::Detail::Format(pattern, key1, value1, key2, value2);
}
}
inline std::string Object(Detail::TextView label, Detail::TextView details)
{
    if (label.empty()) return std::string(details);
    if (details.empty() || details == label) return std::string(label);
    return Detail::Format(ObjectFormat, "{label}", label, "{details}", details);
}
inline std::string Quarter(Detail::TextView project, Detail::TextView content)
{
    return Detail::Format(QuarterFormat, "{project}", project.substr(0, project.find_first_of("\r\n")),
                          "{first_line}", content.substr(0, content.find_first_of("\r\n")));
}
}}
