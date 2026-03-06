type operation =  
  | S of int * int
  | L of int * int
  | N of int * int * int

let m = [|1; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0; 0|]
let r = [|-1; -1; -1|]

let nand a b =
  if a = 1 && b = 1 then 0 else 1

let step p =
  match p with
  | [] -> []
  | S(x, b) :: p' -> r.(x) <- b; p'
  | L(i, x) :: p' -> r.(x) <- m.(i); p'
  | N(x, y, z) :: p' -> if r.(x) = -1 || r.(y) = -1 
                          then failwith "Undefined register" 
                          else r.(z) <- nand r.(x) r.(y); p'

let rec run p =
  match p with
  | [] -> ()
  | _ -> let p' = step p in run p'

let prog = [S(0, 1); L(0, 1); N(0, 1, 2)]

let () =
  run prog;
  Printf.printf "R[0] = %d\n" r.(0);
  Printf.printf "R[1] = %d\n" r.(1);
  Printf.printf "R[2] = %d\n" r.(2)



      