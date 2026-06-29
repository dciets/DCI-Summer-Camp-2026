Rails.application.routes.draw do
  resources :sessions, param: :uid, only: [:new, :create, :show, :update]
  get '/sessions' => redirect('/')
  root "sessions#index"
  # Define your application routes per the DSL in https://guides.rubyonrails.org/routing.html

  get "up" => "rails/health#show", as: :rails_health_check
end
