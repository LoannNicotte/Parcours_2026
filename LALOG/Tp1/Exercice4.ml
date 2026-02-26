type expr = 
  | Var of string
  | Float of float
  | Add of expr * expr
  | Sub of expr * expr
  | Mul of expr * expr
  | Div of expr * expr

let rec eval e env=
  match e with
  | Var v -> List.assoc v env
  | Float f -> f
  | Add(e1, e2) -> eval e1 env +. eval e2 env
  | Sub(e1, e2) -> eval e1 env -. eval e2 env
  | Mul(e1, e2) -> eval e1 env *. eval e2 env
  | Div(e1, e2) -> eval e1 env /. eval e2 env

let rec string_of_expr e =
  match e with
  | Var v -> v
  | Float f -> string_of_float f
  | Add(e1, e2) -> "(" ^ string_of_expr e1 ^ "+" ^ string_of_expr e2 ^ ")"
  | Sub(e1, e2) -> "(" ^ string_of_expr e1 ^ "-" ^ string_of_expr e2 ^ ")"
  | Mul(e1, e2) -> "(" ^ string_of_expr e1 ^ "*" ^ string_of_expr e2 ^ ")"
  | Div(e1, e2) -> "(" ^ string_of_expr e1 ^ "/" ^ string_of_expr e2 ^ ")"

let rec derive e v =
  match e with
  | Var v ->
  | Float f ->
  | Add(e1, e2) ->
  | Sub(e1, e2) ->
  | Mul(e1, e2) -> 
  | Div(e1, e2) ->


let e1 = Add(Sub(Float 4., Float 10.), Mul(Float 2.0, Div(Var "y", Var "x")))

(* Exemple complet utilisant tout *)
let () =
  (* Expression: (4 - 10) + (2 * (y / x)) *)
  print_endline "=== Exemple complet ===\n";
  
  (* Affichage de l'expression *)
  Printf.printf "Expression: %s\n" (string_of_expr e1);
  
  (* Environnement avec les variables *)
  let env = [("x", 2.0); ("y", 8.0)] in
  Printf.printf "Environnement: x=2, y=8\n";
  
  (* Evaluation *)
  let resultat = eval e1 env in
  Printf.printf "Resultat: %s = %g\n" (string_of_expr e1) resultat;
  
  (* Verification manuelle: (4-10) + (2 * (8/2)) = -6 + (2*4) = -6 + 8 = 2 *)
  print_endline "\nVerification: (4-10) + (2*(8/2)) = -6 + 8 = 2 ✓"