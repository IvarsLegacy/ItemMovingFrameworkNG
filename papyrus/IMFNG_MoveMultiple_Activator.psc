Scriptname IMFNG_MoveMultiple_Activator extends ObjectReference

String Property ProfileName Auto
String Property SubProfilesCSV Auto ; Example: "Armor,Weapons,Potions"

Event OnActivate(ObjectReference akActionRef)
    If akActionRef != Game.GetPlayer()
        Return
    EndIf

    Bool result = ItemMovingFrameworkNG.MoveSubProfiles(ProfileName, SubProfilesCSV)

    If result
        Debug.Notification("ItemMovingFrameworkNG: Multiple SubProfiles moved.")
    Else
        Debug.Notification("ItemMovingFrameworkNG: Multiple SubProfiles failed.")
    EndIf
EndEvent