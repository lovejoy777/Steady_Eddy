; =========================================================================
; Menu, Story, Instructions, Signposts, NPCs & Victory Screen Strings
; =========================================================================

; --- Title Menu Strings ---
Menu_Header_String:
    .db "SELECT AN OPTION WITH SPACE or FIRE", 0
Menu_Opt1_String:
    .db "Play Game", 0
Menu_Opt2_String:
    .db "The Story", 0
Menu_Opt3_String:
    .db "Instructions", 0
Menu_Opt4_String:
    .db "Credits", 0

Space_Press_String:
    .db "Press", 0
Space_ToPlay_String:
    .db "To Play", 0
Menu_ToPlay_String:
    .db "To Play", 0
Space_ToReturn_String:
    .db "To Return", 0
Space_Page2_String:
    .db "For Page 2", 0
Space_Page3_String:
    .db "For Page 3", 0
Space_ToClose_String:
    .db "To Close", 0

; --- Story Screen Strings ---
Story_Header_String:
    .db "T H E   S T O R Y", 0
Story_Line1_String:
    .db "Greedy Baron Grime wants 80 gold", 0
Story_Line2_String:
    .db "coins by sundown or he will take", 0
Story_Line3_String:
    .db "Auntie Bunty's beloved cottage!", 0
Story_Line4_String:
    .db "Gather 40 coins in the Forest and", 0
Story_Line5_String:
    .db "40 more deep in the Lava Caverns.", 0
Story_Line6_String:
    .db "Talk to Bunty & Denis along the way!", 0

; --- Instructions Screen Strings (3 Pages with 16x16 Icons) ---
Instr_P1_Header:
    .db "C O N T R O L S  (1/3)", 0
Instr_P2_Header:
    .db "F R I E N D S  (2/3)", 0
Instr_P3_Header:
    .db "D A N G E R S  &  M A G I C  (3/3)", 0

Instr_Move_Hdr:
    .db "MOVE & CLIMB:", 0
Instr_Move_Txt:
    .db "Left/Right Arrows or Joystick", 0
Instr_Climb_Hdr:
    .db "LADDERS & INTERACT:", 0
Instr_Climb_Txt:
    .db "UP/DOWN Climb - UP Talks/Reads", 0
Instr_Jump_Hdr:
    .db "JUMP:", 0
Instr_Jump_Txt:
    .db "Spacebar or Joystick Fire", 0

Instr_Eddy_Hdr:
    .db "EDDY:", 0
Instr_Eddy_Txt:
    .db "Climb ladders - watch high drops!", 0
Instr_Bunty_Hdr:
    .db "AUNTIE BUNTY:", 0
Instr_Bunty_Txt:
    .db "Needs 80 gold coins to save home", 0
Instr_Denis_Hdr:
    .db "DENIS THE MINER:", 0
Instr_Denis_Txt:
    .db "Guides Eddy through Lava Caverns", 0
Instr_Sign_Hdr:
    .db "SIGNPOSTS:", 0
Instr_Sign_Txt:
    .db "Press UP to read trail warnings", 0

Instr_Gimp_Hdr:
    .db "GIMPS:", 0
Instr_Gimp_Txt:
    .db "Follow a set path - study them", 0
Instr_Blob_Hdr:
    .db "BLOBS:", 0
Instr_Blob_Txt:
    .db "Wake up when Eddy draws close", 0
Instr_Coin_Hdr:
    .db "COINS:", 0
Instr_Coin_Txt:
    .db "Collect all 40 to open exit portal", 0
Instr_Pot_Hdr:
    .db "BOTTLED POTIONS:", 0
Instr_Pot_Txt:
    .db "Drink to summon a magic portal", 0
Instr_Port_Hdr:
    .db "MAGIC PORTALS:", 0
Instr_Port_Txt:
    .db "Step inside to teleport", 0

; --- Pre-Game Intro Card ---
Intro_Title_String:
    .db "SAVE AUNTIE BUNTY'S COTTAGE!", 0
Intro_Line1_String:
    .db "Baron Grime demands 80 gold coins", 0
Intro_Line2_String:
    .db "by sundown to spare Bunty's home", 0
Intro_Line3_String:
    .db "Speak to Auntie Bunty ahead, then", 0
Intro_Line4_String:
    .db "gather all 40 coins in each land", 0

; --- Dialog Box Headers & Prompt ---
Sign_Header_String:
    .db "- Bunty's Wisdom -", 0
Bunty_Header_String:
    .db "- Auntie Bunty -", 0
Denis_Header_String:
    .db "- Denis the Miner -", 0

; --- Auntie Bunty NPC Dialogues (World 0) ---
Bunty_W0_Start:
    .db "Eddy! Baron Grime wants 80 coins", 0
    .db "by sundown or I lose my cottage!", 0
    .db "Gather 40 in the forest first", 0

Bunty_W0_End:
    .db "Splendid work! Get these last few", 0
    .db "Enter the portal to the caverns -", 0
    .db "my friend Denis will guide you", 0

; --- Denis the Miner NPC Dialogues (World 1) ---
Denis_W1_Start:
    .db "Welcome lad! Bunty sent word.", 0
    .db "Watch the bubbling lava ahead -", 0
    .db "40 more gold coins lie within", 0

Denis_W1_End:
    .db "Collect these last few coins &", 0
    .db "Step into the final portal -", 0
    .db "Bunty's cottage is the other side", 0

; --- World 0 Signposts (3 consecutive null-terminated lines each) ---
Sign_W0_1:
    .db "Welcome traveler! Home lies far", 0
    .db "to the east beyond the old caves.", 0
    .db "Watch your step on high drops!", 0

Sign_W0_2:
    .db "Beware the patrolling Gimps!", 0
    .db "One touch sends Eddy spinning", 0
    .db "Time your jumps carefully", 0

Sign_W0_3:
    .db "Bottled potions unlock secret", 0
    .db "magical portals across the land.", 0
    .db "Keep your eyes peeled for them", 0

Sign_W0_4:
    .db "Sleeping Blobs wake when you", 0
    .db "draw near. Slip past quickly", 0
    .db "before they block Your path", 0

Sign_W0_5:
    .db "Gather all 40 coins in the forest", 0
    .db "to summon the Magic Exit Portal", 0
    .db "leading down into the lava caves", 0

Sign_W0_6:
    .db "When You collect all 40 coins", 0
    .db "The portal to the Caves of ", 0
    .db "Lava will appear", 0

Sign_W0_7:
    .db "A few more careful steps and", 0
    .db "You will see the portal", 0
    .db "You are so close, Go Eddy....", 0

; --- World 1 Signposts (3 consecutive null-terminated lines each) ---
Sign_W1_1:
    .db "These deep caverns echo with", 0
    .db "ancient magic. Bunty's cottage", 0
    .db "lies just past the far ridge", 0

Sign_W1_2:
    .db "Bunty's Warning!", 0
    .db "DO NOT Drink the green potion", 0
    .db "unless you have missed some coins", 0

Sign_W1_3:
    .db "The exit portal is close ahead!", 0
    .db "Speak to Denis by the ridge and", 0
    .db "save Auntie Bunty's cottage", 0

Sign_W1_4:
    .db "You are in a Gooey Trap!", 0
    .db "Keep jumping left and You", 0
    .db "might get loose ......", 0

; --- Victory Screen Strings ---
Win_Header_String:
    .db "CONGRATULATIONS!", 0
Win_Line1_String:
    .db "You paid Baron Grime all 80 coins", 0
Win_Line2_String:
    .db "and saved Auntie Bunty's cottage", 0
Win_Line3_String:
    .db "More worlds might be created.....", 0


; Title Screen Text Strings
Loading_String:         db "Loading the Magic...", 0
Title_Tagline_String:   db "Guide Eddy Through the Worlds", 0
Title_Goal1_String:     db "* Collect all coins to open the Exit", 0
Title_Goal2_String:     db "* Drink potions to unlock Portals", 0
Title_Goal3_String:     db "* Press UP when on a SignPost", 0
Title_Controls_String:  db "Arrows/Stick: Move  Space/Btn1: Jump", 0
Title_Credits_String:   db "Press [C] for Credits", 0
Press_Enter_String:     db "Press JUMP to Play", 0
Blank_Start_String:     db "                           ", 0

; Credits Screen Text Strings
Cred_Header_String:     db "C R E D I T S", 0
Cred_Line1_String:      db "Code & Design: Steve (Lovejoy777)", 0
Cred_Line2_String:      db "Tiles & Sprites: Brackeys Free Pack", 0
Cred_Line3_String:      db "itch.io/brackeys-platformer-bundle", 0
Cred_Line4_String:      db "Huge Thanks: Agon Discord Community", 0
Cred_Line5_String:      db "Built in eZ80 ASM for Agon Light 2", 0
Cred_Back_String:       db "Press JUMP to Return", 0

; Screen Transitions
Trans_Ready_String:     db "G E T   R E A D Y !", 0
Trans_Teleport_String:  db "T E L E P O R T I N G . . .", 0
Trans_World2_String:    db "W O R L D   2   -   T H E   C A V E", 0

; Game Over Text Strings
Gameover_String:        db "G A M E   O V E R", 0
GO_Score_Label:         db "FINAL SCORE : ", 0
GO_Coins_Label:         db "COINS FOUND : ", 0
Rank_Poor_String:       db "RANK: POOR...", 0
Rank_NotBad_String:     db "RANK: NOT BAD!", 0
Rank_Great_String:      db "RANK: GREAT RUN!", 0
Rank_Legend_String:     db "RANK: LEGENDARY!", 0
Rank_Perfect_String:    db "RANK: PERFECTION!", 0

Title_Mode_Label_String: db "Mode: ", 0
Title_Mode_Norm_String:  db "Hard ", 0
Title_Mode_Easy_String:  db "Easy ", 0

; HUD strings
Hud_Score_String:       db "Score", 0  
Hud_Coins_String:       db "Coins", 0  
Hud_World_String:       db "World", 0
Hud_Lives_String:       db "Lives", 0
Hud_Debug_String:       db "Debug", 0 