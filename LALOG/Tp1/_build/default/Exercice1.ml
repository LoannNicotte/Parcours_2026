(* color: string ("White" ou "Black") *)
(* figure: string ("Pique", "Coeur", "Carreau", "Trefle") *)
(* valeur: int (1-10) ou string ("Valet", "Dame", "Roi", "As") *)

type card = {valeur: int; color: string; figure: string}

let all_the_card color =
    let valeurs = [1; 2; 3; 4; 5; 6; 7; 8; 9; 10; 11; 12; 13; 14] in
    let figures = ["Pique"; "Coeur"; "Carreau"; "Trefle"] in
    let rec aux v f =
        match v with
        | [] -> []
        | h::t -> (match f with
                    | [] -> aux t figures
                    | h2::t2 -> {valeur = h; color = color; figure = h2} :: aux v t2)
    in aux valeurs figures

let string_of_card card =
    let string_of_valeur v =
        match v with
        | 11 -> "Valet"
        | 12 -> "Dame"
        | 13 -> "Roi"
        | 14 -> "As"
        | n -> string_of_int n
    in
    (string_of_valeur card.valeur) ^ " of " ^ card.color ^ " of " ^ card.figure

let rec print_list_of_cards cards =
    match cards with
    | [] -> ()
    | h::t -> print_endline (string_of_card h); print_list_of_cards t

let _a = print_list_of_cards (all_the_card "White")


