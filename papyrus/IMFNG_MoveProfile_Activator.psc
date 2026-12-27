Scriptname IMFNG_MoveProfile_Activator extends ObjectReference

String Property ProfileName Auto
String Property SubProfileName Auto

Event OnActivate(ObjectReference akActionRef)
    If akActionRef != Game.GetPlayer()
        Return
    EndIf

    Bool result = ItemMovingFrameworkNG.MoveProfile(ProfileName, SubProfileName)

    If result
        Debug.Notification("ItemMovingFrameworkNG: SubProfile moved.")
    Else
        Debug.Notification("ItemMovingFrameworkNG: SubProfile failed.")
    EndIf
EndEvent