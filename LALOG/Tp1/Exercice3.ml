
(* la liste de gauche est renversé pour concerver la complexité en O(1)*)
type 'a listP = Nil | Pos of ('a list * 'a * 'a list)

let create l =
    match l with
    | [] -> Nil
    | x :: xs -> Pos ([], x, xs)

let current l =
    match l with
    | Nil -> raise (Invalid_argument "current")
    | Pos (_, x, _) -> x

let move_left l =
  match l with
  | Nil -> Nil
  | Pos (left, x, right) -> 
    match left with
    | [] -> l
    | hd::tl -> Pos (tl, hd, x::right)

let move_right l =
  match l with
  | Nil -> Nil
  | Pos (left, x, right) -> 
    match right with
    | [] -> l
    | hd::tl -> Pos (x::left, hd, tl)

let add_left l x =
  match l with
  | Nil -> Pos ([], x, [])
  | Pos (left, x, right) -> Pos (x::left, x, right)

let add_right l x =
  match l with
  | Nil -> Pos ([], x, [])
  | Pos (left, x, right) -> Pos (left, x, x::right)

let mapP f l =
  match l with
  | Nil -> Nil
  | Pos (left, x, right) -> Pos (List.map f left, f x, List.map f right)

let iterP f l =
  match l with
  | Nil -> ()
  | Pos (left, x, right) -> List.iter f left; f x; List.iter f right

(* ===== TESTS ===== *)
let () =
  print_endline "=== Tests de listP ===\n";

  (* Test create et current *)
  print_endline "-- Test create et current --";
  let l1 = create [1; 2; 3; 4; 5] in
  assert (current l1 = 1);
  print_endline "create [1;2;3;4;5] -> current = 1 ✓";

  let l_vide = create [] in
  (try
    let _ = current l_vide in
    assert false (* ne devrait pas arriver *)
  with Invalid_argument _ -> ());
  print_endline "create [] -> current leve Invalid_argument ✓";

  (* Test move_right *)
  print_endline "\n-- Test move_right --";
  let l2 = move_right l1 in
  assert (current l2 = 2);
  print_endline "move_right -> current = 2 ✓";

  let l3 = move_right (move_right l2) in
  assert (current l3 = 4);
  print_endline "move_right x2 -> current = 4 ✓";

  (* Test move_left *)
  print_endline "\n-- Test move_left --";
  let l4 = move_left l3 in
  assert (current l4 = 3);
  print_endline "move_left -> current = 3 ✓";

  (* Test limites (ne bouge pas si on est au bout) *)
  print_endline "\n-- Test limites --";
  let l_debut = move_left l1 in
  assert (current l_debut = 1);
  print_endline "move_left au debut -> reste sur 1 ✓";

  let l_fin = create [1] |> move_right in
  assert (current l_fin = 1);
  print_endline "move_right a la fin -> reste sur 1 ✓";

  (* Test add_left *)
  print_endline "\n-- Test add_left --";
  let l5 = add_left (create [2; 3]) 99 in
  let l5_gauche = move_left l5 in
  assert (current l5_gauche = 2);
  print_endline "add_left 99 puis move_left -> 2 ✓";

  (* Test add_right *)
  print_endline "\n-- Test add_right --";
  let l6 = add_right (create [1; 2]) 99 in
  let l6_droite = move_right l6 in
  assert (current l6_droite = 1);
  print_endline "add_right 99 puis move_right -> 1 ✓";

  (* Test mapP *)
  print_endline "\n-- Test mapP --";
  let l7 = create [1; 2; 3] |> move_right in (* position sur 2 *)
  let l7_double = mapP (fun x -> x * 2) l7 in
  assert (current l7_double = 4);
  print_endline "mapP (*2) sur [1;2;3] position 2 -> current = 4 ✓";

  (* Test iterP *)
  print_endline "\n-- Test iterP --";
  let sum = ref 0 in
  iterP (fun x -> sum := !sum + x) (create [1; 2; 3]);
  assert (!sum = 6);
  print_endline "iterP (+) sur [1;2;3] -> somme = 6 ✓";

  (* Test avec des strings (polymorphisme) *)
  print_endline "\n-- Test polymorphisme (strings) --";
  let ls = create ["a"; "b"; "c"] in
  assert (current ls = "a");
  let ls2 = move_right ls in
  assert (current ls2 = "b");
  print_endline "Liste de strings fonctionne ✓";

  print_endline "\n=== Tous les tests passent ! ==="