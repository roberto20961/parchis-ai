# include "AIPlayer.h"
# include "../../include/model/Parchis.h"

const float masinf = 9999999999.0, menosinf = -9999999999.0;
const float gana = masinf / 10.f, pierde = menosinf / 10.f;
const int num_pieces = 2;
const int PROFUNDIDAD_MINIMAX = 4; // Umbral maximo de profundidad para el metodo MiniMax
const int PROFUNDIDAD_ALFABETA = 7; // Umbral maximo de profundidad para la poda Alfa_Beta
const float epsilon = 0.5;

bool AIPlayer::move(){
   cout << COUT_ORANGE_BOLD << "Realizo un movimiento automatico" << COUT_NOCOLOR << endl;

   color c_piece;
   int id_piece;
   int dice;
   think(c_piece, id_piece, dice);

   cout << COUT_ORANGE_BOLD << "Movimiento elegido: " << str(c_piece) << " " << id_piece << " " << dice << COUT_NOCOLOR << endl;

   actual->movePiece(c_piece, id_piece, dice);
   return true;
}

//******************************************************************************************************************************
// INICIO FUNCIONES 
//******************************************************************************************************************************

void AIPlayer::thinkAleatorio(color& c_piece, int& id_piece, int& dice) const
{
   // El id de mi jugador actual.
   int player = actual->getCurrentPlayerId();

   // Vector que almacenará los dados que se pueden usar para el movimiento
   vector<int> current_dices; 
   // Vector que almacenará los ids de las fichas que se pueden mover para el dado elegido.
   vector<tuple<color, int>> current_pieces;

   // Se obtiene el vector de dados que se pueden usar para el movimiento
   current_dices = actual->getAvailableNormalDices(player);
   // Elijo un dado de forma aleatoria.
   dice = current_dices[rand() % current_dices.size()];

   // Se obtiene el vector de fichas que se pueden mover para el dado elegido
   current_pieces = actual->getAvailablePieces(player, dice);  

   // Si tengo fichas para el dado elegido muevo una al azar.
   if (current_pieces.size() > 0){
      int random_id = rand() % current_pieces.size();
      id_piece = get<1>(current_pieces[random_id]); // get<i>(tuple<...>) me devuelve el i-ésimo
      c_piece = get<0>(current_pieces[random_id]); // elemento de la tupla
   }
   else{
      // Si no tengo fichas para el dado elegido, pasa turno (la macro SKIP_TURN me permite no mover).
      id_piece = SKIP_TURN;
      c_piece = actual->getCurrentColor(); // Le tengo que indicar mi color actual al pasar turno.
   }
}


void AIPlayer::thinkFichaMasAdelantada(color &c_piece, int &id_piece, int &dice) const
{
   thinkAleatorio(c_piece, id_piece, dice);

   int player = actual->getCurrentPlayerId();
   vector<tuple<color, int>> current_pieces = actual->getAvailablePieces(player, dice);

   int id_ficha_mas_adelantada = -1;
   color col_ficha_mas_adelantada = none;
   int min_distancia_meta = 9999;

   for(int i = 0; i<current_pieces.size(); ++i){
      
      color col = get<0>(current_pieces[i]);
      int id = get<1>(current_pieces[i]);
      int distancia_meta = actual->distanceToGoal(col, id);

      if(distancia_meta < min_distancia_meta){

         min_distancia_meta = distancia_meta;
         col_ficha_mas_adelantada = col;
         id_ficha_mas_adelantada = id;
      }
   }

   if(id_ficha_mas_adelantada == -1){

      id_piece = SKIP_TURN;
      c_piece = actual->getCurrentColor();
   }
   else{
      
      id_piece = id_ficha_mas_adelantada;
      c_piece = col_ficha_mas_adelantada;
   }
}


void AIPlayer::thinkMejorOpcion(color& c_piece, int& id_piece, int& dice) const
{
   ParchisBros hijos = actual->getChildren();
   bool me_quedo_con_esta_accion = false;

   for(ParchisBros::Iterator it = hijos.begin(); it != hijos.end(); ++it){

      Parchis siguiente_hijo = *it;

      if(siguiente_hijo.isEatingMove() || siguiente_hijo.isGoalMove() || (siguiente_hijo.gameOver() && siguiente_hijo.getWinner() == this->jugador)){
         me_quedo_con_esta_accion = true;
         c_piece = it.getMovedColor();
         id_piece = it.getMovedPieceId();
         dice = it.getMovedDiceValue();
      }
   }

   if(!me_quedo_con_esta_accion) thinkFichaMasAdelantada(c_piece, id_piece, dice);
}


float Minimax(const Parchis &actual, int jugador, int profundidad, int profundidad_max, color &c_piece, int &id_piece, int &dice, Heuristic *heuristic)
{
   if(profundidad == profundidad_max || actual.gameOver()) return heuristic->evaluate(actual, jugador);
   
   else if(actual.getCurrentPlayerId() == jugador){

      float valor = menosinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){

            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
            return valor;
         }

         float new_val = Minimax(nuevo_hijo, jugador, profundidad+1, profundidad_max, c_piece, id_piece, dice, heuristic);

         if(new_val > valor){

            valor = new_val;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
         }
      }

      return valor;
   }

   else{

      float valor = masinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){
         
         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){
            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            return heuristic->evaluate(actual, jugador);
         }

         float new_val = Minimax(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, heuristic);

         if(new_val < valor) valor = new_val;
      }
      
      return valor;
   }
}

float Alfabeta(const Parchis &actual, int jugador, int profundidad, int profundidad_max, color &c_piece, int &id_piece, int &dice, float alpha, float beta, Heuristic *heuristic)
{
   if(profundidad == profundidad_max || actual.gameOver()) return heuristic->evaluate(actual, jugador);

   else if(actual.getCurrentPlayerId() == jugador){

      float valor = menosinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()) {

            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            if (profundidad == 0) {
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
            return valor;
         }

         float new_val = Alfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val > valor){

            valor = new_val;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
         }

         if(valor > alpha)
            alpha = valor;

         if(alpha >= beta) break;
      }

      return valor;
   }

   else{

      float valor = masinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){
            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            return heuristic->evaluate(actual, jugador);
         }

         float new_val = Alfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val < valor) valor = new_val;

         if(valor < beta) beta = valor;

         if(alpha >= beta) break;
      }

      return valor;
   }
}

float OrdenacionAlfabeta(const Parchis &actual, int jugador, int profundidad, int profundidad_max, color &c_piece, int &id_piece, int &dice, float alpha, float beta, Heuristic *heuristic)
{
   if(profundidad == profundidad_max || actual.gameOver()) return heuristic->evaluate(actual, jugador);

   else if(actual.getCurrentPlayerId() == jugador){

      float valor = menosinf;
      vector<ParchisSis> rama = actual.getChildrenList();
      vector<pair<float, int>> indices;

      if(profundidad <= 2){

         for(int i = 0; i<rama.size(); ++i){
            ParchisSis hijo_i = rama[i];
            Parchis nuevo_hijo = *hijo_i;
            indices.push_back({heuristic->evaluate(nuevo_hijo, jugador), i});
         }

         sort(indices.begin(), indices.end(), greater<>());
      }

      else{
         for(int i = 0; i<rama.size(); ++i){
            indices.push_back({1, i});
         }
      }

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[indices[i].second];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()) {

            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            if (profundidad == 0) {
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
            return valor;
         }

         float new_val = OrdenacionAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val > valor){

            valor = new_val;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
         }

         if(valor > alpha)
            alpha = valor;

         if(alpha >= beta) break;
      }

      return valor;
   }

   else{

      float valor = masinf;
      vector<ParchisSis> rama = actual.getChildrenList();
      vector<pair<float, int>> indices;

      if(profundidad <= 2){

         for(int i = 0; i<rama.size(); ++i){
            ParchisSis hijo_i = rama[i];
            Parchis nuevo_hijo = *hijo_i;
            indices.push_back({heuristic->evaluate(nuevo_hijo, jugador), i});
         }

         sort(indices.begin(), indices.end());
      }

      else{
         for(int i = 0; i<rama.size(); ++i){
            indices.push_back({1, i});
         }
      }

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[indices[i].second];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){
            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            return heuristic->evaluate(actual, jugador);
         }

         float new_val = OrdenacionAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val < valor) valor = new_val;

         if(valor < beta) beta = valor;

         if(alpha >= beta) break;
      }

      return valor;
   }
}

float ProbabilisticaAlfabeta(const Parchis &actual, int jugador, int profundidad, int profundidad_max, color &c_piece, int &id_piece, int &dice, float alpha, float beta, Heuristic *heuristic)
{
   if(profundidad == profundidad_max || actual.gameOver()) return heuristic->evaluate(actual, jugador);

   else if(actual.getCurrentPlayerId() == jugador){

      float valor = menosinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()) {

            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            if (profundidad == 0) {
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
            return valor;
         }

         float new_val = ProbabilisticaAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val > valor){

            valor = new_val;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
         }

         if(valor > alpha)
            alpha = valor;

         if((beta - alpha) < epsilon) break;
      }

      return valor;
   }

   else{

      float valor = masinf;
      vector<ParchisSis> rama = actual.getChildrenList();

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[i];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){
            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            return heuristic->evaluate(actual, jugador);
         }

         float new_val = ProbabilisticaAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val < valor) valor = new_val;

         if(valor < beta) beta = valor;

         if((beta - alpha) < epsilon) break;
      }

      return valor;
   }
}

float MezclaAlfabeta(const Parchis &actual, int jugador, int profundidad, int profundidad_max, color &c_piece, int &id_piece, int &dice, float alpha, float beta, Heuristic *heuristic)
{
   if(profundidad == profundidad_max || actual.gameOver()) return heuristic->evaluate(actual, jugador);

   else if(actual.getCurrentPlayerId() == jugador){

      float valor = menosinf;
      vector<ParchisSis> rama = actual.getChildrenList();
      vector<pair<float, int>> indices;

      if(profundidad <= 2){

         for(int i = 0; i<rama.size(); ++i){
            ParchisSis hijo_i = rama[i];
            Parchis nuevo_hijo = *hijo_i;
            indices.push_back({heuristic->evaluate(nuevo_hijo, jugador), i});
         }

         sort(indices.begin(), indices.end(), greater<>());
      }

      else{
         for(int i = 0; i<rama.size(); ++i){
            indices.push_back({1, i});
         }
      }

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[indices[i].second];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()) {

            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            if (profundidad == 0) {
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
            return valor;
         }

         float new_val = OrdenacionAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val > valor){

            valor = new_val;
            if(profundidad == 0){
               c_piece = hijo_i.getMovedColor();
               id_piece = hijo_i.getMovedPieceId();
               dice = hijo_i.getMovedDiceValue();
            }
         }

         if(valor > alpha)
            alpha = valor;

         if((beta - alpha) < epsilon) break;
      }

      return valor;
   }

   else{

      float valor = masinf;
      vector<ParchisSis> rama = actual.getChildrenList();
      vector<pair<float, int>> indices;

      if(profundidad <= 2){

         for(int i = 0; i<rama.size(); ++i){
            ParchisSis hijo_i = rama[i];
            Parchis nuevo_hijo = *hijo_i;
            indices.push_back({heuristic->evaluate(nuevo_hijo, jugador), i});
         }

         sort(indices.begin(), indices.end());
      }

      else{
         for(int i = 0; i<rama.size(); ++i){
            indices.push_back({1, i});
         }
      }

      for(int i = 0; i < rama.size(); i++){

         ParchisSis hijo_i = rama[indices[i].second];
         Parchis nuevo_hijo = *hijo_i;

         if(NodeCounter::isLimitReached()){
            cout << "Límite de nodos alcanzado, devolviendo el mejor nodo parcial" << endl;
            return heuristic->evaluate(actual, jugador);
         }

         float new_val = OrdenacionAlfabeta(nuevo_hijo, jugador, profundidad + 1, profundidad_max, c_piece, id_piece, dice, alpha, beta, heuristic);

         if(new_val < valor) valor = new_val;

         if(valor < beta) beta = valor;

         if((beta - alpha) < epsilon) break;
      }

      return valor;
   }
}

//******************************************************************************************************************************
// FIN FUNCIONES 
//******************************************************************************************************************************

void AIPlayer::think(color& c_piece, int& id_piece, int& dice) const
{
   float valor = 0;
   float alpha = menosinf;
   float beta = masinf;
   ValoracionTest valoracionTest;
   NuevaHeuristica nuevaHeuristica;

   switch (id)
   {
   case 0:
      valor = Alfabeta(*actual, jugador, 0, PROFUNDIDAD_ALFABETA, c_piece, id_piece, dice, alpha, beta, &valoracionTest);
      break;

   case 1:
      // Mi implementación definitiva: alfa-beta con ordenación de nodos.
      valor = OrdenacionAlfabeta(*actual, jugador, 0, PROFUNDIDAD_ALFABETA, c_piece, id_piece, dice, alpha, beta, &nuevaHeuristica);
      break;

   case 2:
      thinkMejorOpcion(c_piece, id_piece, dice);
      break;

   case 3:
      valor = Minimax(*actual, jugador, 0, PROFUNDIDAD_MINIMAX, c_piece, id_piece, dice, &nuevaHeuristica);
      break;

   case 4:
      valor = Alfabeta(*actual, jugador, 0, PROFUNDIDAD_ALFABETA, c_piece, id_piece, dice, alpha, beta, &nuevaHeuristica);
      break;

   case 5:
      valor = ProbabilisticaAlfabeta(*actual, jugador, 0, PROFUNDIDAD_ALFABETA, c_piece, id_piece, dice, alpha, beta, &nuevaHeuristica);
      break;

   case 6:
      valor = MezclaAlfabeta(*actual, jugador, 0, PROFUNDIDAD_ALFABETA, c_piece, id_piece, dice, alpha, beta, &nuevaHeuristica);
      break;
   }
}

float ValoracionTest::getHeuristic(const Parchis& estado, int jugador) const{
   // Heurística de prueba proporcionada para validar el funcionamiento del algoritmo de búsqueda.


   int ganador = estado.getWinner();
   int oponente = (jugador + 1) % 2;

   // Si hay un ganador, devuelvo más/menos infinito, según si he ganado yo o el oponente.
   if (ganador == jugador){
      return gana;
   }
   else if (ganador == oponente){
      return pierde;
   }
   else{
      // Colores que juega mi jugador y colores del oponente
      vector<color> my_colors = estado.getPlayerColors(jugador);
      vector<color> op_colors = estado.getPlayerColors(oponente);

      // Recorro todas las fichas de mi jugador
      int puntuacion_jugador = 0;
      // Recorro colores de mi jugador.
      for (int i = 0; i < my_colors.size(); i++){
         color c = my_colors[i];
         // Recorro las fichas de ese color.
         for (int j = 0; j < num_pieces; j++){
            // Valoro positivamente que la ficha esté en casilla segura o meta.
            if (estado.isSafePiece(c, j)){
               puntuacion_jugador++;
            }
            else if (estado.getBoard().getPiece(c, j).get_box().type == goal){
               puntuacion_jugador += 5;
            }
         }
      }

      // Recorro todas las fichas del oponente
      int puntuacion_oponente = 0;
      // Recorro colores del oponente.
      for (int i = 0; i < op_colors.size(); i++){
         color c = op_colors[i];
         // Recorro las fichas de ese color.
         for (int j = 0; j < num_pieces; j++){
            if (estado.isSafePiece(c, j)){
               // Valoro negativamente que la ficha esté en casilla segura o meta.
               puntuacion_oponente++;
            }
            else if (estado.getBoard().getPiece(c, j).get_box().type == goal){
               puntuacion_oponente += 5;
            }
         }
      }

      // Devuelvo la puntuación de mi jugador menos la puntuación del oponente.
      return puntuacion_jugador - puntuacion_oponente;
   }
}

//******************************************************************************************************************************
// INICIO HEURISTICAS
//******************************************************************************************************************************

float NuevaHeuristica::getHeuristic(const Parchis& estado, int jugador) const
{
   int ganador = estado.getWinner();
   int oponente = (jugador + 1) % 2;

   if (ganador == jugador){
      return gana;
   }
   else if (ganador == oponente){
      return pierde;
   }
   else{
      vector<color> my_colors = estado.getPlayerColors(jugador);
      vector<color> op_colors = estado.getPlayerColors(oponente);

      float puntuacion_jugador = 0;
      float puntuacion_enemigo = 0;

      color last_c = get<0>(estado.getLastAction());
      int last_p = get<1>(estado.getLastAction());

      // CÁLCULO PUNTUACION_JUGADOR
      vector<int> dados_c = estado.getAvailableNormalDices(jugador);

      for(int i = 0; i<my_colors.size(); ++i){
         color c = my_colors[i];

         for(int d = 0; d<dados_c.size(); ++d){

            for(int p = 0; p<num_pieces; ++p){
               if(estado.isLegalMove(estado.getBoard().getPiece(c, p), dados_c[d])){

                  Box mover = estado.computeMove(estado.getBoard().getPiece(c, p), dados_c[d]);
                  vector<pair<color, int>> estadoBox = estado.boxState(mover);
                  
                  if(estadoBox.size() == 1 && (get<0>(estadoBox[0]) == op_colors[0] || get<0>(estadoBox[0]) == op_colors[1])){
                     if(!estado.isSafeBox(mover)) puntuacion_jugador += 8;
                  }
               }
            }
         }
      }

      for(int i = 0; i<my_colors.size(); ++i){
         color c = my_colors[i];

         for(int j = 0; j<num_pieces; ++j){

            puntuacion_jugador -= estado.distanceToGoal(c, j)/10;

            if(estado.isEatingMove()) if(get<0>(estado.eatenPiece()) == c && get<1>(estado.eatenPiece()) == j) puntuacion_jugador -= 12;

            if(estado.isGoalMove()) if(c == last_c && j == last_p) puntuacion_jugador += 14;

            if(estado.goalBounce()) if(last_c == c && last_p == j) puntuacion_jugador -= 10;

            if(estado.getBoard().getPiece(c, j).get_box().type == final_queue) puntuacion_jugador += 3;

            if(estado.getBoard().getPiece(c, j).get_box().type == home) puntuacion_jugador -= 3;

            if(estado.isWall(estado.getBoard().getPiece(c, j).get_box()) == c && estado.getBoard().getPiece(c, j).get_box().type != final_queue) puntuacion_jugador += 3;
         }
      }

      // CÁLCULO PUNTUACION_ENEMIGO
      vector<int> dados_o = estado.getAvailableNormalDices(oponente);

      for(int i = 0; i<op_colors.size(); ++i){
         color c = op_colors[i];

         for(int d = 0; d<dados_o.size(); ++d){

            for(int p = 0; p<num_pieces; ++p){
               if(estado.isLegalMove(estado.getBoard().getPiece(c, p), dados_o[d])){

                  Box mover = estado.computeMove(estado.getBoard().getPiece(c, p), dados_o[d]);
                  vector<pair<color, int>> estadoBox = estado.boxState(mover);
                  
                  if(estadoBox.size() == 1 && (get<0>(estadoBox[0]) == op_colors[0] || get<0>(estadoBox[0]) == op_colors[1])){
                     if(!estado.isSafeBox(mover)) puntuacion_enemigo += 8;
                  }
               }
            }
         }
      }

      for(int i = 0; i<op_colors.size(); ++i){
         color c = op_colors[i];

         for(int j = 0; j<num_pieces; ++j){

            puntuacion_enemigo -= estado.distanceToGoal(c, j)/10;

            if(estado.isEatingMove()) if(get<0>(estado.eatenPiece()) == c && get<1>(estado.eatenPiece()) == j) puntuacion_enemigo -= 12;

            if(estado.isGoalMove()) if(c == last_c && j == last_p) puntuacion_enemigo += 14;

            if(estado.goalBounce()) if(last_c == c && last_p == j) puntuacion_enemigo -= 10;

            if(estado.getBoard().getPiece(c, j).get_box().type == final_queue) puntuacion_enemigo += 3;

            if(estado.getBoard().getPiece(c, j).get_box().type == home) puntuacion_enemigo -= 3;

            if(estado.isWall(estado.getBoard().getPiece(c, j).get_box()) == c && estado.getBoard().getPiece(c, j).get_box().type != final_queue) puntuacion_enemigo += 3;
         }
      }

      return puntuacion_jugador - puntuacion_enemigo*0.6;
   }
}

//******************************************************************************************************************************
// FIN HEURISTICAS
//******************************************************************************************************************************