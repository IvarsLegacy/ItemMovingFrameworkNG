Scriptname IMFNG_MoveAll_Activator extends ObjectReference

String Property ProfileName Auto

Event OnActivate(ObjectReference akActionRef)
    If akActionRef != Game.GetPlayer()
        Return
    EndIf

    Bool result = ItemMovingFrameworkNG.MoveAll(ProfileName)

    If result
        Debug.Notification("ItemMovingFrameworkNG: MoveAll executed.")
    Else
        Debug.Notification("ItemMovingFrameworkNG: MoveAll failed.")
    EndIf
EndEvent